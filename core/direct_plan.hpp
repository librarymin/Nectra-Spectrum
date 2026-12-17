#pragma once
#include "encoding.hpp"
namespace prism::encoding {
struct DirectRequest {
 Codec codec=Codec::H264;Container container=Container::MP4;
 int depth=8,width=1920,height=1080,fps=30,quality=12,backgroundMode=1;
 bool transparent=false,showText=false,backgroundImage=false,artwork=false,cpuGraphics=false;
};
std::string directRejection(const DirectRequest&);
int directQP(int quality);
std::string directDemuxer(Codec);
std::vector<std::string> directMuxArgs(Container,Codec);
}
