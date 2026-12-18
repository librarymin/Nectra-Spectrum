#include "direct_plan.hpp"
#include <stdexcept>
#include <charconv>
#include <algorithm>
namespace prism::encoding {
std::string directRejection(const DirectRequest& r){
 if(r.codec!=Codec::H264&&r.codec!=Codec::HEVC&&r.codec!=Codec::AV1)return "Direct mode supports H.264/HEVC/AV1 only";
 if(r.container!=Container::MP4&&r.container!=Container::MKV)return "Direct mode supports MP4/MKV only";
 if(r.depth!=8||r.transparent)return "Direct mode requires opaque 8-bit output";
 if(r.cpuGraphics)return "Direct mode requires D3D12 graphics";
 if(r.backgroundMode!=1||r.showText||r.backgroundImage||r.artwork)return "Direct mode requires solid background, no images or text";
 if(r.width<2||r.height<2||r.width>3840||r.height>3840||r.width%2||r.height%2||r.fps<1||r.fps>60)return "Unsupported direct resolution or frame rate";
 return {};
}
int directQP(int quality){return quality>=24?15:quality>=12?19:23;}
int directQP(Codec c,int quality){return c==Codec::AV1?4*directQP(quality):directQP(quality);}
std::string directDemuxer(Codec c){if(c==Codec::H264)return "h264";if(c==Codec::HEVC)return "hevc";if(c==Codec::AV1)return "obu";throw std::invalid_argument("Unsupported direct codec");}
std::vector<std::string> directInputArgs(Codec c,int fps){
 if(fps<1||fps>60)throw std::invalid_argument("Invalid native frame rate");
 return {"-fflags","+genpts",c==Codec::AV1?"-framerate":"-r",std::to_string(fps),"-f",directDemuxer(c)};
}
std::vector<unsigned char> directPacket(Codec c,std::span<const unsigned char> bytes){
 if(bytes.empty())throw std::invalid_argument("Empty native packet");
 if(c!=Codec::AV1){(void)directDemuxer(c);return {bytes.begin(),bytes.end()};}
 // AV1 low-overhead OBUs carry explicit LEB128 lengths. Refuse malformed
 // data instead of handing the muxer a corrupt stream. Supply TD when absent.
 std::size_t pos=0;bool first=true,delimiter=false,frame=false;
 while(pos<bytes.size()){
  unsigned header=bytes[pos++],kind=(header>>3)&15u;
  if((header&0x81u)||!(header&2u)||kind==0)throw std::runtime_error("Invalid AV1 OBU header");
  if(first){delimiter=kind==2;first=false;}
  if(header&4u){if(pos>=bytes.size()||(bytes[pos++]&7u))throw std::runtime_error("Invalid AV1 OBU extension");}
  std::uint64_t length=0;bool terminated=false;
  for(unsigned i=0;i<8&&pos<bytes.size();++i){unsigned b=bytes[pos++];length|=std::uint64_t(b&127u)<<(7*i);if(!(b&128u)){terminated=true;break;}}
  if(!terminated||length>bytes.size()-pos||(kind==2&&length!=0))throw std::runtime_error("Invalid AV1 OBU length");
  if(kind==3||kind==6)frame=true;
  pos+=static_cast<std::size_t>(length);
 }
 if(!frame)throw std::runtime_error("AV1 packet has no frame OBU");
 std::vector<unsigned char> out;out.reserve(bytes.size()+(delimiter?0:2));
 if(!delimiter){out.push_back(0x12);out.push_back(0);}
 out.insert(out.end(),bytes.begin(),bytes.end());return out;
}
void DirectMuxProgress::line(std::string_view s){
 if(!s.empty()&&s.back()=='\r')s.remove_suffix(1);
 if(s.starts_with("frame=")){
  s.remove_prefix(6);while(!s.empty()&&s.front()==' ')s.remove_prefix(1);
  while(!s.empty()&&s.back()==' ')s.remove_suffix(1);
  int n=0;auto result=std::from_chars(s.data(),s.data()+s.size(),n);
  if(result.ec!=std::errc()||result.ptr!=s.data()+s.size()||n<0||n<frame_)invalid_=true;else frame_=n;
 }else if(s=="progress=end")ended_=true;
}
void DirectMuxProgress::feed(std::string_view data){
 for(char ch:data){
  if(ch=='\n'){line(tail_);tail_.clear();}
  else if(tail_.size()<4096)tail_+=ch;else invalid_=true;
 }
}
std::vector<std::string> directMuxArgs(Container c,Codec codec){
 (void)directDemuxer(codec);
 std::vector<std::string> a={"-c:v","copy","-c:a","aac","-b:a","320k"};
 if(c==Container::MP4){if(codec==Codec::HEVC)a.insert(a.end(),{"-tag:v","hvc1"});else if(codec==Codec::AV1)a.insert(a.end(),{"-tag:v","av01"});a.insert(a.end(),{"-movflags","+faststart","-f","mp4"});}
 else if(c==Container::MKV)a.insert(a.end(),{"-f","matroska"});
 else throw std::invalid_argument("Unsupported direct container");
 return a;
}
}
