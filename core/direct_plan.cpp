#include "direct_plan.hpp"
#include <stdexcept>
namespace prism::encoding {
std::string directRejection(const DirectRequest& r){
 if(r.codec!=Codec::H264&&r.codec!=Codec::HEVC)return "Direct mode supports H.264/HEVC only";
 if(r.container!=Container::MP4&&r.container!=Container::MKV)return "Direct mode supports MP4/MKV only";
 if(r.depth!=8||r.transparent)return "Direct mode requires opaque 8-bit output";
 if(r.cpuGraphics)return "Direct mode requires D3D12 graphics";
 if(r.backgroundMode!=1||r.showText||r.backgroundImage||r.artwork)return "Direct mode requires solid background, no images or text";
 if(r.width<2||r.height<2||r.width>3840||r.height>3840||r.width%2||r.height%2||r.fps<1||r.fps>60)return "Unsupported direct resolution or frame rate";
 return {};
}
int directQP(int quality){return quality>=24?15:quality>=12?19:23;}
std::string directDemuxer(Codec c){if(c==Codec::H264)return "h264";if(c==Codec::HEVC)return "hevc";throw std::invalid_argument("Unsupported direct codec");}
std::vector<std::string> directMuxArgs(Container c,Codec codec){
 (void)directDemuxer(codec);
 std::vector<std::string> a={"-c:v","copy","-c:a","aac","-b:a","320k"};
 if(c==Container::MP4){if(codec==Codec::HEVC)a.insert(a.end(),{"-tag:v","hvc1"});a.insert(a.end(),{"-movflags","+faststart","-f","mp4"});}
 else if(c==Container::MKV)a.insert(a.end(),{"-f","matroska"});
 else throw std::invalid_argument("Unsupported direct container");
 return a;
}
}
