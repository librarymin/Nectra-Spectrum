#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wrl/client.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include "backend.hpp"
#include "shader_source.hpp"
#include <algorithm>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <limits>
#include <chrono>
#include <cmath>
#include <cfloat>
#include <array>
namespace prism::gpu {
using Microsoft::WRL::ComPtr;
namespace {
std::string hrMessage(HRESULT hr,const char* where){std::ostringstream s;s<<where<<" (HRESULT 0x"<<std::hex<<static_cast<unsigned long>(hr)<<")";return s.str();}
void check(HRESULT hr,const char* where){if(FAILED(hr))throw std::runtime_error(hrMessage(hr,where));}
std::string utf8(const wchar_t* value){int len=WideCharToMultiByte(CP_UTF8,0,value,-1,nullptr,0,nullptr,nullptr);if(len<=1)return {};std::string s(static_cast<size_t>(len),'\0');WideCharToMultiByte(CP_UTF8,0,value,-1,s.data(),len,nullptr,nullptr);s.pop_back();return s;}
struct Event{HANDLE handle=CreateEventW(nullptr,FALSE,FALSE,nullptr);~Event(){if(handle)CloseHandle(handle);}};
D3D12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE type){D3D12_HEAP_PROPERTIES h{};h.Type=type;h.CPUPageProperty=D3D12_CPU_PAGE_PROPERTY_UNKNOWN;h.MemoryPoolPreference=D3D12_MEMORY_POOL_UNKNOWN;h.CreationNodeMask=1;h.VisibleNodeMask=1;return h;}
D3D12_RESOURCE_DESC buffer(UINT64 size){D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=size;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.Format=DXGI_FORMAT_UNKNOWN;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;return d;}
D3D12_RESOURCE_BARRIER transition(ID3D12Resource* resource,D3D12_RESOURCE_STATES from,D3D12_RESOURCE_STATES to){D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition.pResource=resource;b.Transition.StateBefore=from;b.Transition.StateAfter=to;b.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;return b;}
ComPtr<ID3DBlob> shader(const char* source,const char* filename,const char* entry,const char* target){ComPtr<ID3DBlob> blob,errors;HRESULT hr=D3DCompile(source,std::strlen(source),filename,nullptr,nullptr,entry,target,D3DCOMPILE_ENABLE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,blob.GetAddressOf(),errors.GetAddressOf());if(FAILED(hr)){std::string e=errors?std::string(static_cast<const char*>(errors->GetBufferPointer()),errors->GetBufferSize()):"";throw std::runtime_error(hrMessage(hr,"HLSL compile")+" "+e);}return blob;}
}
struct Renderer::Impl{
 ComPtr<IDXGIAdapter1> adapter;
 ComPtr<ID3D12Device> device;
 ComPtr<ID3D12CommandQueue> queue;
 struct Slot {
  ComPtr<ID3D12CommandAllocator> allocator;
  ComPtr<ID3D12GraphicsCommandList> list;
  ComPtr<ID3D12Resource> readback,upload,timestampReadback;
  UINT64 uploadCapacity=0,fence=0;
  std::chrono::steady_clock::time_point submittedAt{};
 };
 std::array<Slot,3> buffers;
 FrameSlots fifo;
 unsigned maxFrames;

 ComPtr<ID3D12Fence> fence;
 ComPtr<ID3D12RootSignature> root,postRoot;
 ComPtr<ID3D12PipelineState> pipeline,postPipeline,postFloatPipeline;
 ComPtr<ID3D12DescriptorHeap> rtv,srv;
 ComPtr<ID3D12Resource> target,blurA,blurB,composite,encodeTarget;
 ComPtr<ID3D12QueryHeap> timestamps;
 UINT rtvStride=0,srvStride=0;UINT64 timestampFrequency=0;Timings measured;
 Event fenceEvent;
 UINT64 fenceValue=0,readbackBytes=0;
 D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
 int width=0,height=0;
 bool usable=true,floatBlur=false;
 std::string name;
 explicit Impl(bool warp,unsigned frames,std::uint32_t vendor):maxFrames(std::clamp(frames,1u,3u)){
  if(!fenceEvent.handle)throw std::runtime_error("Cannot create fence event");
  UINT flags=0;wchar_t debugValue[8]{};if(GetEnvironmentVariableW(L"PRISM_D3D12_DEBUG",debugValue,8)&&debugValue[0]==L'1'){ComPtr<ID3D12Debug> debug;if(SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(debug.GetAddressOf())))){debug->EnableDebugLayer();flags=DXGI_CREATE_FACTORY_DEBUG;}}
  ComPtr<IDXGIFactory6> factory;HRESULT factoryResult=CreateDXGIFactory2(flags,IID_PPV_ARGS(factory.GetAddressOf()));if(FAILED(factoryResult)&&flags)factoryResult=CreateDXGIFactory2(0,IID_PPV_ARGS(factory.ReleaseAndGetAddressOf()));check(factoryResult,"CreateDXGIFactory2");
  if(warp&&vendor)throw std::invalid_argument("WARP cannot select a hardware vendor");
  if(warp){check(factory->EnumWarpAdapter(IID_PPV_ARGS(adapter.GetAddressOf())),"EnumWarpAdapter");check(D3D12CreateDevice(adapter.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(device.GetAddressOf())),"Create WARP device");}
  else{
   for(UINT index=0;;index++){ComPtr<IDXGIAdapter1> candidate;HRESULT hr=factory->EnumAdapterByGpuPreference(index,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(candidate.GetAddressOf()));if(hr==DXGI_ERROR_NOT_FOUND)break;check(hr,"EnumAdapterByGpuPreference");
    DXGI_ADAPTER_DESC1 desc{};if(FAILED(candidate->GetDesc1(&desc))||(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)||(vendor&&desc.VendorId!=vendor))continue;
    if(SUCCEEDED(D3D12CreateDevice(candidate.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(device.ReleaseAndGetAddressOf())))){adapter=candidate;break;}}
   if(!device)throw std::runtime_error(vendor?"No matching hardware DirectX 12 adapter":"No hardware DirectX 12 adapter");
  }
  DXGI_ADAPTER_DESC1 desc{};check(adapter->GetDesc1(&desc),"GetDesc1");name=utf8(desc.Description);
  D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;check(device->CreateCommandQueue(&q,IID_PPV_ARGS(queue.GetAddressOf())),"CreateCommandQueue");

  check(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(fence.GetAddressOf())),"CreateFence");
  D3D12_DESCRIPTOR_HEAP_DESC rh{};rh.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;rh.NumDescriptors=5;check(device->CreateDescriptorHeap(&rh,IID_PPV_ARGS(rtv.GetAddressOf())),"Create RTV heap");
  rtvStride=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  D3D12_DESCRIPTOR_HEAP_DESC sh{};sh.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;sh.NumDescriptors=4;sh.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;check(device->CreateDescriptorHeap(&sh,IID_PPV_ARGS(srv.GetAddressOf())),"Create bloom SRV heap");srvStride=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  initTiming();
  createPipeline();
 }
 void createPipeline(){
  D3D12_ROOT_PARAMETER p{};p.ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;p.Constants.ShaderRegister=0;p.Constants.RegisterSpace=0;p.Constants.Num32BitValues=4;p.ShaderVisibility=D3D12_SHADER_VISIBILITY_ALL;
  D3D12_ROOT_SIGNATURE_DESC rs{};rs.NumParameters=1;rs.pParameters=&p;rs.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
  ComPtr<ID3DBlob> serialized,error;HRESULT hr=D3D12SerializeRootSignature(&rs,D3D_ROOT_SIGNATURE_VERSION_1,serialized.GetAddressOf(),error.GetAddressOf());if(FAILED(hr)){std::string e=error?std::string(static_cast<const char*>(error->GetBufferPointer()),error->GetBufferSize()):"";throw std::runtime_error(hrMessage(hr,"Serialize root signature")+" "+e);}
  check(device->CreateRootSignature(0,serialized->GetBufferPointer(),serialized->GetBufferSize(),IID_PPV_ARGS(root.GetAddressOf())),"Create root signature");
  auto vs=shader(primitiveShader,"primitives.hlsl","VSMain","vs_5_1"),ps=shader(primitiveShader,"primitives.hlsl","PSMain","ps_5_1");
  const D3D12_INPUT_ELEMENT_DESC inputs[]={
   {"FROMPOINT",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA,1},
   {"TOPOINT",0,DXGI_FORMAT_R32G32_FLOAT,0,8,D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA,1},
   {"PARAMETERS",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA,1},
   {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,32,D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA,1}};
  D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};d.pRootSignature=root.Get();d.VS={vs->GetBufferPointer(),vs->GetBufferSize()};d.PS={ps->GetBufferPointer(),ps->GetBufferSize()};
  d.InputLayout={inputs,4};d.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;d.SampleMask=std::numeric_limits<UINT>::max();d.NumRenderTargets=1;d.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
  auto& b=d.BlendState.RenderTarget[0];b.BlendEnable=TRUE;b.LogicOpEnable=FALSE;b.SrcBlend=D3D12_BLEND_ONE;b.DestBlend=D3D12_BLEND_INV_SRC_ALPHA;b.BlendOp=D3D12_BLEND_OP_ADD;b.SrcBlendAlpha=D3D12_BLEND_ONE;b.DestBlendAlpha=D3D12_BLEND_INV_SRC_ALPHA;b.BlendOpAlpha=D3D12_BLEND_OP_ADD;b.LogicOp=D3D12_LOGIC_OP_NOOP;b.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
  d.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;d.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;d.RasterizerState.DepthClipEnable=TRUE;d.RasterizerState.ConservativeRaster=D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
  d.DepthStencilState.DepthEnable=FALSE;d.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ZERO;d.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_ALWAYS;d.DepthStencilState.StencilEnable=FALSE;d.DepthStencilState.StencilReadMask=D3D12_DEFAULT_STENCIL_READ_MASK;d.DepthStencilState.StencilWriteMask=D3D12_DEFAULT_STENCIL_WRITE_MASK;
  d.DepthStencilState.FrontFace={D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_COMPARISON_FUNC_ALWAYS};d.DepthStencilState.BackFace=d.DepthStencilState.FrontFace;
  check(device->CreateGraphicsPipelineState(&d,IID_PPV_ARGS(pipeline.GetAddressOf())),"Create graphics pipeline");
  createPostPipeline(d);
 }
 void initTiming(){
  if(FAILED(queue->GetTimestampFrequency(&timestampFrequency))||!timestampFrequency)return;
  D3D12_QUERY_HEAP_DESC desc{};desc.Type=D3D12_QUERY_HEAP_TYPE_TIMESTAMP;desc.Count=2*maxFrames;
  if(FAILED(device->CreateQueryHeap(&desc,IID_PPV_ARGS(timestamps.GetAddressOf())))){timestamps.Reset();return;}

 }
 D3D12_CPU_DESCRIPTOR_HANDLE rtvAt(UINT i){auto h=rtv->GetCPUDescriptorHandleForHeapStart();h.ptr+=static_cast<SIZE_T>(i)*rtvStride;return h;}
 D3D12_CPU_DESCRIPTOR_HANDLE srvCpu(UINT i){auto h=srv->GetCPUDescriptorHandleForHeapStart();h.ptr+=static_cast<SIZE_T>(i)*srvStride;return h;}
 D3D12_GPU_DESCRIPTOR_HANDLE srvGpu(UINT i){auto h=srv->GetGPUDescriptorHandleForHeapStart();h.ptr+=static_cast<UINT64>(i)*srvStride;return h;}
 void createPostPipeline(D3D12_GRAPHICS_PIPELINE_STATE_DESC d){
  D3D12_DESCRIPTOR_RANGE ranges[2]{};D3D12_ROOT_PARAMETER params[3]{};
  for(UINT i=0;i<2;i++){ranges[i].RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;ranges[i].NumDescriptors=1;ranges[i].BaseShaderRegister=i;ranges[i].OffsetInDescriptorsFromTableStart=0;params[i].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;params[i].DescriptorTable.NumDescriptorRanges=1;params[i].DescriptorTable.pDescriptorRanges=&ranges[i];params[i].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;}
  params[2].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;params[2].Constants.Num32BitValues=8;params[2].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
  D3D12_STATIC_SAMPLER_DESC sampler{};sampler.Filter=D3D12_FILTER_MIN_MAG_MIP_LINEAR;sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;sampler.MaxAnisotropy=1;sampler.ComparisonFunc=D3D12_COMPARISON_FUNC_NEVER;sampler.BorderColor=D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;sampler.MaxLOD=FLT_MAX;sampler.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
  D3D12_ROOT_SIGNATURE_DESC rs{};rs.NumParameters=3;rs.pParameters=params;rs.NumStaticSamplers=1;rs.pStaticSamplers=&sampler;rs.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
  ComPtr<ID3DBlob> serialized,errors;check(D3D12SerializeRootSignature(&rs,D3D_ROOT_SIGNATURE_VERSION_1,serialized.GetAddressOf(),errors.GetAddressOf()),"Serialize bloom root");
  check(device->CreateRootSignature(0,serialized->GetBufferPointer(),serialized->GetBufferSize(),IID_PPV_ARGS(postRoot.GetAddressOf())),"Create bloom root");
  auto vs=shader(bloomShader,"bloom.hlsl","BloomVS","vs_5_1"),ps=shader(bloomShader,"bloom.hlsl","BloomPS","ps_5_1");
  d.pRootSignature=postRoot.Get();d.VS={vs->GetBufferPointer(),vs->GetBufferSize()};d.PS={ps->GetBufferPointer(),ps->GetBufferSize()};d.InputLayout={nullptr,0};d.BlendState.RenderTarget[0].BlendEnable=FALSE;
  check(device->CreateGraphicsPipelineState(&d,IID_PPV_ARGS(postPipeline.GetAddressOf())),"Create bloom pipeline");
  d.RTVFormats[0]=DXGI_FORMAT_R16G16B16A16_FLOAT;
  // Keep Classic available even if the device cannot create the optional FP16 PSO.
  if(FAILED(device->CreateGraphicsPipelineState(&d,IID_PPV_ARGS(postFloatPipeline.GetAddressOf()))))postFloatPipeline.Reset();
 }
 void createSurface(ComPtr<ID3D12Resource>& out,int w,int h,UINT ri,int si,DXGI_FORMAT format=DXGI_FORMAT_R8G8B8A8_UNORM){
  auto defaultHeap=heap(D3D12_HEAP_TYPE_DEFAULT);
  D3D12_RESOURCE_DESC tex{};tex.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;tex.Width=w;tex.Height=h;tex.DepthOrArraySize=1;tex.MipLevels=1;tex.Format=format;tex.SampleDesc.Count=1;tex.Layout=D3D12_TEXTURE_LAYOUT_UNKNOWN;tex.Flags=D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
  D3D12_CLEAR_VALUE clear{};clear.Format=tex.Format;
  check(device->CreateCommittedResource(&defaultHeap,D3D12_HEAP_FLAG_NONE,&tex,D3D12_RESOURCE_STATE_RENDER_TARGET,&clear,IID_PPV_ARGS(out.ReleaseAndGetAddressOf())),"Create render/post target");
  device->CreateRenderTargetView(out.Get(),nullptr,rtvAt(ri));
  if(si>=0){D3D12_SHADER_RESOURCE_VIEW_DESC view{};view.Format=tex.Format;view.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;view.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;view.Texture2D.MipLevels=1;device->CreateShaderResourceView(out.Get(),&view,srvCpu(static_cast<UINT>(si)));}
 }
 void ensureSurface(int w,int h,bool bloom,bool cinematic){
  if(w!=width||h!=height||!target){
   if(fifo.pending())throw std::logic_error("Drain GPU queue before resizing");
   target.Reset();blurA.Reset();blurB.Reset();composite.Reset();encodeTarget.Reset();
   for(auto& slot:buffers)slot.readback.Reset();
   width=0;height=0;
   createSurface(target,w,h,0,0);
   auto tex=target->GetDesc();device->GetCopyableFootprints(&tex,0,1,0,&footprint,nullptr,nullptr,&readbackBytes);
   // QImage wraps complete padded rows, including the last row's padding.
   readbackBytes=std::max<UINT64>(readbackBytes,footprint.Offset+UINT64(footprint.Footprint.RowPitch)*h);
   width=w;height=h;fifo=FrameSlots(frameDepth(w,h,maxFrames));
  }
  if(bloom){
   if(cinematic&&!postFloatPipeline)throw std::runtime_error("FP16 Bloom is unavailable on this GPU");
   if((blurA||blurB)&&floatBlur!=cinematic){
    if(fifo.pending())throw std::logic_error("Drain GPU queue before changing Bloom precision");
    blurA.Reset();blurB.Reset();
   }
   floatBlur=cinematic;
   const auto fmt=cinematic?DXGI_FORMAT_R16G16B16A16_FLOAT:DXGI_FORMAT_R8G8B8A8_UNORM;
   if(!blurA)createSurface(blurA,(w+1)/2,(h+1)/2,1,1,fmt);
   if(!blurB)createSurface(blurB,(w+1)/2,(h+1)/2,2,2,fmt);
   if(!composite)createSurface(composite,w,h,3,3);
  }
 }
 void ensureSlot(Slot& slot,bool cpuReadback){
  if(!slot.allocator){
   check(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(slot.allocator.GetAddressOf())),"Create frame allocator");
   check(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,slot.allocator.Get(),nullptr,IID_PPV_ARGS(slot.list.GetAddressOf())),"Create frame command list");
   check(slot.list->Close(),"Close initial frame list");
  }
  auto rbHeap=heap(D3D12_HEAP_TYPE_READBACK);
  if(cpuReadback&&!slot.readback){auto rb=buffer(readbackBytes);check(device->CreateCommittedResource(&rbHeap,D3D12_HEAP_FLAG_NONE,&rb,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(slot.readback.GetAddressOf())),"Create frame readback");}
  if(timestamps&&!slot.timestampReadback){auto rb=buffer(2*sizeof(UINT64));if(FAILED(device->CreateCommittedResource(&rbHeap,D3D12_HEAP_FLAG_NONE,&rb,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(slot.timestampReadback.GetAddressOf()))))slot.timestampReadback.Reset();}
 }
 void postPass(ID3D12GraphicsCommandList* list,UINT destination,int w,int h,UINT source,UINT glow,float mode,float dx,float dy,const Bloom& bloom){
  list->SetPipelineState((destination==1||destination==2)&&bloom.quality==1?postFloatPipeline.Get():postPipeline.Get());
  auto rtvHandle=rtvAt(destination);list->OMSetRenderTargets(1,&rtvHandle,FALSE,nullptr);D3D12_VIEWPORT vp{0,0,float(w),float(h),0,1};D3D12_RECT sc{0,0,w,h};list->RSSetViewports(1,&vp);list->RSSetScissorRects(1,&sc);
  list->SetGraphicsRootDescriptorTable(0,srvGpu(source));list->SetGraphicsRootDescriptorTable(1,srvGpu(glow));const float constants[8]={dx,dy,std::clamp(bloom.threshold,0.f,.95f),std::clamp(bloom.strength,0.f,2.f)*2*(bloom.quality==1?1.35f:1.f),mode,0,0,0};list->SetGraphicsRoot32BitConstants(2,8,constants,0);
  list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);list->DrawInstanced(3,1,0,0);
 }
 void ensureUpload(Slot& slot,UINT64 size){
  if(slot.upload&&size<=slot.uploadCapacity)return;slot.upload.Reset();slot.uploadCapacity=std::max<UINT64>(4096,size*2);auto desc=buffer(slot.uploadCapacity);auto upHeap=heap(D3D12_HEAP_TYPE_UPLOAD);
  check(device->CreateCommittedResource(&upHeap,D3D12_HEAP_FLAG_NONE,&desc,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(slot.upload.GetAddressOf())),"Create primitive upload buffer");
 }
 void wait(UINT64 value,HANDLE event){
  check(device->GetDeviceRemovedReason(),"D3D12 device removed");
  if(fence->GetCompletedValue()<value){check(fence->SetEventOnCompletion(value,event),"Set fence event");if(WaitForSingleObject(event,15000)!=WAIT_OBJECT_0){usable=false;throw std::runtime_error("D3D12 GPU fence timeout");}}
  check(device->GetDeviceRemovedReason(),"D3D12 device removed");
 }
 ~Impl(){
  // Retire the last submission before releasing any shared targets or slots.
  if(queue&&fence&&fence->GetCompletedValue()<fenceValue){Event retirement;if(retirement.handle&&SUCCEEDED(fence->SetEventOnCompletion(fenceValue,retirement.handle)))WaitForSingleObject(retirement.handle,2000);}
 }
 void submitFrame(const Scene& s,bool native=false){
  if(!usable)throw std::runtime_error("D3D12 backend disabled after GPU failure");
  auto started=std::chrono::steady_clock::now();
  auto instances=pack(s);
  bool bloom=s.bloom.enabled&&std::isfinite(s.bloom.strength)&&s.bloom.strength>0&&std::isfinite(s.bloom.radius)&&std::isfinite(s.bloom.threshold)&&!instances.empty();
  const bool cinematic=s.bloom.quality==1;
  ensureSurface(s.width,s.height,bloom,cinematic);const unsigned index=fifo.next();auto& slot=buffers[index];ensureSlot(slot,!native);
  auto& list=slot.list;auto& allocator=slot.allocator;auto& upload=slot.upload;const UINT64 bytes=instances.size()*sizeof(Instance);
  if(bytes){ensureUpload(slot,bytes);void* ptr=nullptr;D3D12_RANGE range{0,0};check(upload->Map(0,&range,&ptr),"Map primitive upload");std::memcpy(ptr,instances.data(),static_cast<size_t>(bytes));D3D12_RANGE written{0,static_cast<SIZE_T>(bytes)};upload->Unmap(0,&written);}
  check(allocator->Reset(),"Reset command allocator");check(list->Reset(allocator.Get(),pipeline.Get()),"Reset command list");
  if(timestamps&&slot.timestampReadback)list->EndQuery(timestamps.Get(),D3D12_QUERY_TYPE_TIMESTAMP,2*index);
  const auto handle=rtv->GetCPUDescriptorHandleForHeapStart();const float clear[4]={0,0,0,0};list->OMSetRenderTargets(1,&handle,FALSE,nullptr);list->ClearRenderTargetView(handle,clear,0,nullptr);
  D3D12_VIEWPORT vp{0,0,float(width),float(height),0,1};D3D12_RECT sc{0,0,width,height};list->RSSetViewports(1,&vp);list->RSSetScissorRects(1,&sc);list->SetGraphicsRootSignature(root.Get());const float dims[4]={float(width),float(height),cinematic?1.f:0.f,0};list->SetGraphicsRoot32BitConstants(0,4,dims,0);
  if(bytes){D3D12_VERTEX_BUFFER_VIEW vb{upload->GetGPUVirtualAddress(),static_cast<UINT>(bytes),static_cast<UINT>(sizeof(Instance))};list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);list->IASetVertexBuffers(0,1,&vb);list->DrawInstanced(6,static_cast<UINT>(instances.size()),0,0);}

  ID3D12Resource* output=target.Get();
  if(bloom){
   auto b=transition(target.Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&b);
   ID3D12DescriptorHeap* heaps[]={srv.Get()};list->SetDescriptorHeaps(1,heaps);list->SetPipelineState(postPipeline.Get());list->SetGraphicsRootSignature(postRoot.Get());
   float radius=std::clamp(s.bloom.radius,.5f,256.f);int hw=(width+1)/2,hh=(height+1)/2;
   postPass(list.Get(),1,hw,hh,0,0,cinematic?4.f:0.f,radius*.5f/width,0,s.bloom);
   b=transition(blurA.Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&b);
   postPass(list.Get(),2,hw,hh,1,1,cinematic?5.f:1.f,0,radius*.5f/height,s.bloom);
   b=transition(blurB.Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&b);
   postPass(list.Get(),3,width,height,0,2,cinematic?6.f:2.f,0,0,s.bloom);
   D3D12_RESOURCE_BARRIER restore[]={transition(target.Get(),D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET),transition(blurA.Get(),D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET),transition(blurB.Get(),D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET)};list->ResourceBarrier(3,restore);output=composite.Get();
  }
  if(native){
   // The input texture is an independent default-heap resource in COMMON
   // when handed to NVENC. Never read its pixels back into system memory.
   if(!encodeTarget){
    createSurface(encodeTarget,width,height,4,-1);
    // createSurface's initial state is RENDER_TARGET.
   }else{
    auto ready=transition(encodeTarget.Get(),D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_RENDER_TARGET);list->ResourceBarrier(1,&ready);
   }
   auto input=transition(output,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&input);
   ID3D12DescriptorHeap* heaps[]={srv.Get()};list->SetDescriptorHeaps(1,heaps);list->SetPipelineState(postPipeline.Get());list->SetGraphicsRootSignature(postRoot.Get());
   auto h=rtvAt(4);list->OMSetRenderTargets(1,&h,FALSE,nullptr);list->RSSetViewports(1,&vp);list->RSSetScissorRects(1,&sc);
   list->SetGraphicsRootDescriptorTable(0,srvGpu(bloom?3:0));list->SetGraphicsRootDescriptorTable(1,srvGpu(bloom?3:0));
   const float constants[8]={0,0,0,0,3,std::clamp(s.background.r,0.f,1.f),std::clamp(s.background.g,0.f,1.f),std::clamp(s.background.b,0.f,1.f)};
   list->SetGraphicsRoot32BitConstants(2,8,constants,0);list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);list->DrawInstanced(3,1,0,0);
   D3D12_RESOURCE_BARRIER end[]={transition(output,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET),transition(encodeTarget.Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COMMON)};list->ResourceBarrier(2,end);
  }else{
  auto b=transition(output,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_SOURCE);list->ResourceBarrier(1,&b);
  D3D12_TEXTURE_COPY_LOCATION dst{};dst.pResource=slot.readback.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;dst.PlacedFootprint=footprint;D3D12_TEXTURE_COPY_LOCATION src{};src.pResource=output;src.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;src.SubresourceIndex=0;
  list->CopyTextureRegion(&dst,0,0,0,&src,nullptr);b=transition(output,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET);list->ResourceBarrier(1,&b);
  }
  if(timestamps&&slot.timestampReadback){list->EndQuery(timestamps.Get(),D3D12_QUERY_TYPE_TIMESTAMP,2*index+1);list->ResolveQueryData(timestamps.Get(),D3D12_QUERY_TYPE_TIMESTAMP,2*index,2,slot.timestampReadback.Get(),0);}
  check(list->Close(),"Close draw list");ID3D12CommandList* lists[]={list.Get()};queue->ExecuteCommandLists(1,lists);
  slot.fence=++fenceValue;check(queue->Signal(fence.Get(),slot.fence),"Signal GPU frame fence");
  slot.submittedAt=started;fifo.submitted();
 }
 void collectFrame(const std::function<void(LayerView)>& consume){
  if(!usable)throw std::runtime_error("D3D12 backend disabled after GPU failure");
  auto& slot=buffers[fifo.oldest()];wait(slot.fence,fenceEvent.handle);
  auto& timestampReadback=slot.timestampReadback;auto& readback=slot.readback;
  measured.gpuMs=-1;if(timestamps&&timestampReadback){void* mapped=nullptr;D3D12_RANGE range{0,2*sizeof(UINT64)};if(SUCCEEDED(timestampReadback->Map(0,&range,&mapped))){UINT64 values[2]{};std::memcpy(values,mapped,sizeof(values));D3D12_RANGE none{0,0};timestampReadback->Unmap(0,&none);if(values[1]>=values[0]&&timestampFrequency)measured.gpuMs=1000.0*double(values[1]-values[0])/double(timestampFrequency);}}
  if(!readback)throw std::logic_error("No CPU readback for native frame");
  void* mapped=nullptr;D3D12_RANGE read{0,static_cast<SIZE_T>(readbackBytes)};check(readback->Map(0,&read,&mapped),"Map GPU readback");
  D3D12_RANGE none{0,0};
  try{
   auto* base=static_cast<const unsigned char*>(mapped)+footprint.Offset;
   LayerView pixels{width,height,footprint.Footprint.RowPitch,{base,static_cast<size_t>(readbackBytes-footprint.Offset)}};
   if(!pixels.valid())throw std::runtime_error("Invalid mapped surface footprint");
   consume(pixels);
  }catch(...){readback->Unmap(0,&none);throw;}
  readback->Unmap(0,&none);measured.wallMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-slot.submittedAt).count();fifo.collected();
 }
};
Renderer::Renderer(bool warp,unsigned maxFrames,std::uint32_t vendor):impl(std::make_unique<Impl>(warp,maxFrames,vendor)){}
Renderer::~Renderer()=default;
void Renderer::submit(const Scene& s){
 if(impl->fifo.pending()&&(s.width!=impl->width||s.height!=impl->height))throw std::logic_error("Drain GPU queue before resizing");
 if(impl->fifo.pending()>=capacity(s.width,s.height))throw std::logic_error("GPU frame queue full");
 try{impl->submitFrame(s);}catch(...){impl->usable=false;throw;}
}
Layer Renderer::collect(){Layer layer;collectInto(layer);return layer;}
void Renderer::collectInto(Layer& layer){collectMapped([&](LayerView pixels){copyLayer(pixels,layer);});}
void Renderer::collectMapped(const std::function<void(LayerView)>& consume){if(!pending())throw std::logic_error("GPU frame queue empty");try{impl->collectFrame(consume);}catch(...){impl->usable=false;throw;}}
unsigned Renderer::pending()const{return impl->fifo.pending();}
unsigned Renderer::capacity(int w,int h)const{return frameDepth(w,h,impl->maxFrames);}
Layer Renderer::render(const Scene& s){if(pending())throw std::logic_error("Drain GPU queue before synchronous render");submit(s);return collect();}
NativeFrame Renderer::renderNative(const Scene& s){
 if(pending())throw std::logic_error("Drain GPU queue before native output");
 if(s.backgroundMode!=1)throw std::invalid_argument("Native output requires solid background");
 try{
  impl->submitFrame(s,true);auto& slot=impl->buffers[impl->fifo.oldest()];impl->wait(slot.fence,impl->fenceEvent.handle);
  impl->fifo.collected();return {impl->device.Get(),impl->encodeTarget.Get(),impl->fence.Get(),slot.fence};
 }catch(...){impl->usable=false;throw;}
}
std::string Renderer::adapter()const{return impl->name;}
Timings Renderer::timings()const{return impl->measured;}
}
