#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <nvEncodeAPI.h>
#include "native_encoder.hpp"
#include <stdexcept>
#include <algorithm>
#include <sstream>
#include <chrono>
#if NVENCAPI_MAJOR_VERSION < 13
#error Native direct NVENC requires Video Codec SDK 13.x
#endif
namespace prism::gpu {
using Microsoft::WRL::ComPtr;
namespace {
void hr(HRESULT h,const char* label){if(FAILED(h))throw std::runtime_error(std::string(label)+" failed");}
void nv(NVENCSTATUS s,const char* label){if(s!=NV_ENC_SUCCESS)throw std::runtime_error(std::string(label)+" (NVENC "+std::to_string(int(s))+")");}
struct Module {HMODULE h=LoadLibraryExW(L"nvEncodeAPI64.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);~Module(){if(h)FreeLibrary(h);}};
struct Event {HANDLE h=CreateEventW(nullptr,FALSE,FALSE,nullptr);~Event(){if(h)CloseHandle(h);}};
}
struct DirectEncoder::Impl {
 encoding::DirectRequest request;
 Renderer renderer{false,1,0x10de}; // same adapter and device for graphics + video encode
 Module module;
 Event completed;
 NV_ENCODE_API_FUNCTION_LIST api{};
 void* session=nullptr;
 ComPtr<ID3D12Resource> bitstream;
 ComPtr<ID3D12Fence> videoFence;
 NV_ENC_REGISTERED_PTR inputRegistered=nullptr,outputRegistered=nullptr;
 DirectTimings measured;
 void* inputTexture=nullptr;
 NV_ENC_INPUT_RESOURCE_D3D12 input{};
 NV_ENC_OUTPUT_RESOURCE_D3D12 output{};
 uint64_t frameNumber=0,inFlight=0;
 bool locked=false,finished=false,initialized=false;
 explicit Impl(const encoding::DirectRequest& r):request(r){
  if(!module.h||!completed.h)throw std::runtime_error("NVIDIA NVENC driver/event unavailable");
  using GetVersion=NVENCSTATUS(NVENCAPI*)(uint32_t*);
  using Create=NVENCSTATUS(NVENCAPI*)(NV_ENCODE_API_FUNCTION_LIST*);
  auto version=reinterpret_cast<GetVersion>(GetProcAddress(module.h,"NvEncodeAPIGetMaxSupportedVersion"));
  auto create=reinterpret_cast<Create>(GetProcAddress(module.h,"NvEncodeAPICreateInstance"));
  if(!version||!create)throw std::runtime_error("NVENC entry points unavailable");
  uint32_t supported=0;nv(version(&supported),"Query NVENC API version");
  if(supported<((NVENCAPI_MAJOR_VERSION<<4)|NVENCAPI_MINOR_VERSION))throw std::runtime_error("NVIDIA driver older than installed SDK");
  api.version=NV_ENCODE_API_FUNCTION_LIST_VER;nv(create(&api),"Create NVENC API");
 }
 void initialize(const NativeFrame& frame){
  auto* device=static_cast<ID3D12Device*>(frame.device);
  NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS open{};open.version=NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS_VER;open.apiVersion=NVENCAPI_VERSION;open.deviceType=NV_ENC_DEVICE_TYPE_DIRECTX;open.device=device;
  nv(api.nvEncOpenEncodeSessionEx(&open,&session),"Open D3D12 NVENC session");
  auto codec=request.codec==encoding::Codec::AV1?NV_ENC_CODEC_AV1_GUID:request.codec==encoding::Codec::HEVC?NV_ENC_CODEC_HEVC_GUID:NV_ENC_CODEC_H264_GUID;
  uint32_t codecCount=0,codecActual=0;nv(api.nvEncGetEncodeGUIDCount(session,&codecCount),"NVENC codec count");
  if(!codecCount||codecCount>256)throw std::runtime_error("No supported NVENC codecs");
  std::vector<GUID> codecs(codecCount);nv(api.nvEncGetEncodeGUIDs(session,codecs.data(),codecCount,&codecActual),"NVENC codecs");
  if(codecActual>codecCount||std::none_of(codecs.begin(),codecs.begin()+codecActual,[&](const GUID& g){return IsEqualGUID(g,codec);}))throw std::runtime_error("Requested native NVENC codec unsupported");
  auto caps=[&](NV_ENC_CAPS cap){NV_ENC_CAPS_PARAM query{};query.version=NV_ENC_CAPS_PARAM_VER;query.capsToQuery=cap;int value=0;nv(api.nvEncGetEncodeCaps(session,codec,&query,&value),"Query NVENC capability");return value;};
  if(request.width>caps(NV_ENC_CAPS_WIDTH_MAX)||request.height>caps(NV_ENC_CAPS_HEIGHT_MAX))throw std::runtime_error("Native resolution unsupported by this GPU");
  // Check native ABGR acceptance explicitly rather than assuming a codec or format.
  uint32_t num=0,actual=0;nv(api.nvEncGetInputFormatCount(session,codec,&num),"NVENC formats count");
  if(!num||num>256)throw std::runtime_error("NVENC input format unsupported");
  std::vector<NV_ENC_BUFFER_FORMAT> formats(num);nv(api.nvEncGetInputFormats(session,codec,formats.data(),num,&actual),"NVENC input formats");
  if(actual>num||std::find(formats.begin(),formats.begin()+actual,NV_ENC_BUFFER_FORMAT_ABGR)==formats.begin()+actual)throw std::runtime_error("NVENC D3D12 RGBA input unsupported");
  NV_ENC_PRESET_CONFIG preset{};preset.version=NV_ENC_PRESET_CONFIG_VER;preset.presetCfg.version=NV_ENC_CONFIG_VER;
  nv(api.nvEncGetEncodePresetConfigEx(session,codec,NV_ENC_PRESET_P4_GUID,NV_ENC_TUNING_INFO_LOW_LATENCY,&preset),"Get NVENC preset");
  auto cfg=preset.presetCfg;cfg.version=NV_ENC_CONFIG_VER;cfg.gopLength=request.fps*2;cfg.frameIntervalP=1;cfg.rcParams.enableLookahead=0;cfg.rcParams.lookaheadDepth=0;cfg.rcParams.enableAQ=0;cfg.rcParams.enableTemporalAQ=0;
  cfg.rcParams.rateControlMode=NV_ENC_PARAMS_RC_CONSTQP;int qp=encoding::directQP(request.codec,request.quality);
  cfg.rcParams.constQP.qpIntra=qp;cfg.rcParams.constQP.qpInterP=qp;cfg.rcParams.constQP.qpInterB=qp;
  // Disable frame reordering and lookahead so every submission yields one packet.
  if(request.codec==encoding::Codec::AV1){
   cfg.profileGUID=NV_ENC_AV1_PROFILE_MAIN_GUID;
   auto& av1=cfg.encodeCodecConfig.av1Config;
   av1.chromaFormatIDC=1;av1.inputBitDepth=NV_ENC_BIT_DEPTH_8;av1.outputBitDepth=NV_ENC_BIT_DEPTH_8;
   av1.idrPeriod=cfg.gopLength;av1.outputAnnexBFormat=0;av1.disableSeqHdr=0;av1.repeatSeqHdr=1;
  }else if(request.codec==encoding::Codec::HEVC){
   cfg.profileGUID=NV_ENC_HEVC_PROFILE_MAIN_GUID;cfg.encodeCodecConfig.hevcConfig.chromaFormatIDC=1;cfg.encodeCodecConfig.hevcConfig.inputBitDepth=NV_ENC_BIT_DEPTH_8;cfg.encodeCodecConfig.hevcConfig.outputBitDepth=NV_ENC_BIT_DEPTH_8;cfg.encodeCodecConfig.hevcConfig.idrPeriod=cfg.gopLength;cfg.encodeCodecConfig.hevcConfig.repeatSPSPPS=1;
  }else{
   cfg.profileGUID=NV_ENC_H264_PROFILE_HIGH_GUID;cfg.encodeCodecConfig.h264Config.chromaFormatIDC=1;cfg.encodeCodecConfig.h264Config.idrPeriod=cfg.gopLength;cfg.encodeCodecConfig.h264Config.repeatSPSPPS=1;
  }
  NV_ENC_INITIALIZE_PARAMS init{};init.version=NV_ENC_INITIALIZE_PARAMS_VER;init.encodeGUID=codec;init.presetGUID=NV_ENC_PRESET_P4_GUID;init.tuningInfo=NV_ENC_TUNING_INFO_LOW_LATENCY;init.encodeWidth=request.width;init.encodeHeight=request.height;init.darWidth=request.width;init.darHeight=request.height;init.frameRateNum=request.fps;init.frameRateDen=1;init.enablePTD=1;init.enableEncodeAsync=0;init.encodeConfig=&cfg;
  nv(api.nvEncInitializeEncoder(session,&init),"Initialize direct NVENC");initialized=true;
  // NVIDIA recommends at least twice the uncompressed YUV size. Allocate
  // twice RGBA size, a conservative bound for the supported resolutions.
  const uint32_t bytes=uint32_t(request.width)*request.height*8;
  D3D12_HEAP_PROPERTIES heap{};heap.Type=D3D12_HEAP_TYPE_READBACK;heap.CreationNodeMask=1;heap.VisibleNodeMask=1;
  D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=bytes;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  hr(device->CreateCommittedResource(&heap,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(bitstream.GetAddressOf())),"Create compressed readback buffer");
  hr(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(videoFence.GetAddressOf())),"Create NVENC fence");
  NV_ENC_REGISTER_RESOURCE in{};in.version=NV_ENC_REGISTER_RESOURCE_VER;in.resourceType=NV_ENC_INPUT_RESOURCE_TYPE_DIRECTX;in.width=request.width;in.height=request.height;in.resourceToRegister=frame.texture;in.bufferFormat=NV_ENC_BUFFER_FORMAT_ABGR;in.bufferUsage=NV_ENC_INPUT_IMAGE;
  NV_ENC_FENCE_POINT_D3D12 registrationFence{};registrationFence.version=NV_ENC_FENCE_POINT_D3D12_VER;registrationFence.pFence=frame.fence;registrationFence.waitValue=frame.fenceValue;registrationFence.bWait=1;in.pInputFencePoint=&registrationFence;
  nv(api.nvEncRegisterResource(session,&in),"Register GPU texture");inputRegistered=in.registeredResource;inputTexture=frame.texture;
  NV_ENC_REGISTER_RESOURCE out{};out.version=NV_ENC_REGISTER_RESOURCE_VER;out.resourceType=NV_ENC_INPUT_RESOURCE_TYPE_DIRECTX;out.width=bytes;out.height=1;out.resourceToRegister=bitstream.Get();out.bufferFormat=NV_ENC_BUFFER_FORMAT_U8;out.bufferUsage=NV_ENC_OUTPUT_BITSTREAM;
  nv(api.nvEncRegisterResource(session,&out),"Register compressed output");outputRegistered=out.registeredResource;
 }
 std::vector<unsigned char> encode(const Scene& s){
  if(finished||inFlight||locked||s.width!=request.width||s.height!=request.height||s.backgroundMode!=1)throw std::invalid_argument("Native frame format changed or encoder closed");
  using Clock=std::chrono::steady_clock;const auto began=Clock::now();
  auto frame=renderer.renderNative(s);const auto rendered=Clock::now();
  if(!session)initialize(frame);
  if(frame.texture!=inputTexture)throw std::runtime_error("Registered GPU texture changed");
  // D3D12 passes registered handles directly; map/unmap is for other APIs.
  input={};input.version=NV_ENC_INPUT_RESOURCE_D3D12_VER;input.pInputBuffer=inputRegistered;input.inputFencePoint.version=NV_ENC_FENCE_POINT_D3D12_VER;input.inputFencePoint.pFence=frame.fence;input.inputFencePoint.waitValue=frame.fenceValue;input.inputFencePoint.bWait=1;
  output={};output.version=NV_ENC_OUTPUT_RESOURCE_D3D12_VER;output.pOutputBuffer=outputRegistered;output.outputFencePoint.version=NV_ENC_FENCE_POINT_D3D12_VER;output.outputFencePoint.pFence=videoFence.Get();output.outputFencePoint.signalValue=frameNumber+1;output.outputFencePoint.bSignal=1;
  NV_ENC_PIC_PARAMS pic{};pic.version=NV_ENC_PIC_PARAMS_VER;pic.inputBuffer=&input;pic.outputBitstream=&output;pic.bufferFmt=NV_ENC_BUFFER_FORMAT_ABGR;pic.inputWidth=request.width;pic.inputHeight=request.height;pic.pictureStruct=NV_ENC_PIC_STRUCT_FRAME;pic.inputTimeStamp=frameNumber;pic.inputDuration=1;
  if(!frameNumber)pic.encodePicFlags=NV_ENC_PIC_FLAG_FORCEIDR|NV_ENC_PIC_FLAG_OUTPUT_SPSPPS;
  nv(api.nvEncEncodePicture(session,&pic),"Encode D3D12 texture");inFlight=frameNumber+1;
  if(videoFence->GetCompletedValue()<frameNumber+1){
   hr(videoFence->SetEventOnCompletion(frameNumber+1,completed.h),"Wait NVENC fence");
   if(WaitForSingleObject(completed.h,15000)!=WAIT_OBJECT_0)throw std::runtime_error("NVENC completion timeout");
  }
  hr(static_cast<ID3D12Device*>(frame.device)->GetDeviceRemovedReason(),"NVENC graphics device");
  NV_ENC_LOCK_BITSTREAM lock{};lock.version=NV_ENC_LOCK_BITSTREAM_VER;lock.outputBitstream=&output;lock.doNotWait=0;
  nv(api.nvEncLockBitstream(session,&lock),"Lock compressed packet");locked=true;
  if(!lock.bitstreamBufferPtr||!lock.bitstreamSizeInBytes||lock.bitstreamSizeInBytes>bitstream->GetDesc().Width)throw std::runtime_error("Invalid compressed packet");
  auto* data=static_cast<const unsigned char*>(lock.bitstreamBufferPtr);
  auto result=encoding::directPacket(request.codec,{data,lock.bitstreamSizeInBytes});
  nv(api.nvEncUnlockBitstream(session,&output),"Unlock compressed packet");locked=false;
  inFlight=0;++frameNumber;
  measured={std::chrono::duration<double,std::milli>(rendered-began).count(),std::chrono::duration<double,std::milli>(Clock::now()-rendered).count(),result.size()};
  return result;
 }
 void finish(){
  if(finished)return;
  if(!initialized||inFlight||locked)throw std::runtime_error("Cannot flush incomplete native encode");
  NV_ENC_PIC_PARAMS eos{};eos.version=NV_ENC_PIC_PARAMS_VER;eos.encodePicFlags=NV_ENC_PIC_FLAG_EOS;nv(api.nvEncEncodePicture(session,&eos),"Flush NVENC");finished=true;
 }
 ~Impl(){
  if(!session)return;
  if(locked){api.nvEncUnlockBitstream(session,&output);locked=false;}
  // A failed submission is never reused. Retire any outstanding encode
  // before unregistering resources; if the fence is lost, destroy session first.
  if(inFlight&&videoFence&&videoFence->GetCompletedValue()<inFlight){
   if(FAILED(videoFence->SetEventOnCompletion(inFlight,completed.h))||WaitForSingleObject(completed.h,2000)!=WAIT_OBJECT_0){api.nvEncDestroyEncoder(session);return;}
  }
  if(initialized&&!finished&&!inFlight){NV_ENC_PIC_PARAMS eos{};eos.version=NV_ENC_PIC_PARAMS_VER;eos.encodePicFlags=NV_ENC_PIC_FLAG_EOS;api.nvEncEncodePicture(session,&eos);}
  if(outputRegistered)api.nvEncUnregisterResource(session,outputRegistered);
  if(inputRegistered)api.nvEncUnregisterResource(session,inputRegistered);
  api.nvEncDestroyEncoder(session);
 }
};
DirectEncoder::DirectEncoder(const encoding::DirectRequest& r){auto failure=encoding::directRejection(r);if(!failure.empty())throw std::invalid_argument(failure);impl=std::make_unique<Impl>(r);}
DirectEncoder::~DirectEncoder()=default;
std::vector<unsigned char> DirectEncoder::encode(const Scene& s){return impl->encode(s);}
void DirectEncoder::finish(){impl->finish();}
std::string DirectEncoder::adapter()const{return impl->renderer.adapter();}
DirectTimings DirectEncoder::timings()const{return impl->measured;}
bool DirectEncoder::compiled(){return true;}
}
