#include "encoding.hpp"
namespace prism::encoding {
Codec codec(std::string_view s){return s=="hevc"?Codec::HEVC:s=="av1"?Codec::AV1:s=="prores"?Codec::ProRes:s=="png"?Codec::PNG:Codec::H264;}
Mode mode(std::string_view s){return s=="cpu"?Mode::Cpu:(s=="nvenc"||s=="direct")?Mode::Nvenc:Mode::Auto;}
Container container(std::string_view s){return s=="mkv"?Container::MKV:Container::MP4;}
std::string extension(Container c){return c==Container::Sequence?"":c==Container::MOV?".mov":c==Container::MKV?".mkv":".mp4";}
std::string codecLabel(Codec c){return c==Codec::HEVC?"HEVC":c==Codec::AV1?"AV1":c==Codec::ProRes?"ProRes 4444":c==Codec::PNG?"PNG sequence":"H.264";}
bool alphaCapable(Codec c){return c==Codec::PNG||c==Codec::ProRes;}
bool depthSelectable(Codec c){return c==Codec::HEVC||c==Codec::AV1;}
Container effectiveContainer(Codec c,Container f){return c==Codec::ProRes?Container::MOV:c==Codec::PNG?Container::Sequence:f==Container::MKV?Container::MKV:Container::MP4;}
std::vector<Plan> candidates(Codec c,Mode m,int quality){
 if(alphaCapable(c)){if(m==Mode::Nvenc)return {};if(c==Codec::PNG)return {{"png",false,{"-c:v","png","-compression_level","5"}}};return {{"prores_ks",false,{"-c:v","prores_ks","-profile:v",quality>=24?"5":"4"}}};}
 const bool high=quality>=24,medium=quality>=12;
 const std::string hq=high?"15":medium?"19":"23";
 const std::string hevcq=high?"17":medium?"21":"25";
 const std::string av1q=high?"20":medium?"27":"34";
 std::vector<Plan> result;
 if(m!=Mode::Cpu){
  auto enc=c==Codec::HEVC?"hevc_nvenc":c==Codec::AV1?"av1_nvenc":"h264_nvenc";
  // NVENC CQ values are not numerically comparable to CPU CRF values.
  result.push_back({enc,true,{"-c:v",enc,"-preset","p4","-rc","vbr","-cq",hq,"-b:v","0"}});
 }
 if(m!=Mode::Nvenc){
  if(c==Codec::H264)result.push_back({"libx264",false,{"-c:v","libx264","-preset","veryfast","-crf",hq}});
  if(c==Codec::HEVC)result.push_back({"libx265",false,{"-c:v","libx265","-preset","fast","-crf",hevcq,"-x265-params","log-level=error"}});
  if(c==Codec::AV1){
   result.push_back({"libsvtav1",false,{"-c:v","libsvtav1","-preset","8","-crf",av1q}});
   result.push_back({"libaom-av1",false,{"-c:v","libaom-av1","-cpu-used","6","-crf",av1q,"-b:v","0"}});
  }
 }
 return result;
}
std::vector<std::string> outputArgs(Codec c,Container f,const Plan& p,int depth,bool transparent){
 f=effectiveContainer(c,f);
 auto a=p.args;
 if(c==Codec::PNG){a.insert(a.end(),{"-pix_fmt",transparent?"rgba":"rgb24","-an","-start_number","0","-f","image2"});return a;}
 if(c==Codec::ProRes){a.insert(a.end(),{"-pix_fmt",transparent?"yuva444p10le":"yuv444p10le","-alpha_bits",transparent?"16":"0","-c:a","pcm_s24le","-f","mov"});return a;}
 std::string pix=depth==10&&depthSelectable(c)?(p.hardware?"p010le":"yuv420p10le"):"yuv420p";
 a.insert(a.end(),{"-vf","format="+pix,"-pix_fmt",pix,"-c:a","aac","-b:a","320k"});
 if(depth==10&&c==Codec::HEVC)a.insert(a.end(),{"-profile:v","main10"});
 if(f==Container::MP4){
  if(c==Codec::HEVC)a.insert(a.end(),{"-tag:v","hvc1"});
  a.insert(a.end(),{"-movflags","+faststart","-f","mp4"});
 }else a.insert(a.end(),{"-f","matroska"});
 return a;
}
}
