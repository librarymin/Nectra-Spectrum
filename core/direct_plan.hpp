#pragma once
#include "encoding.hpp"
#include <span>
#include <cstdint>
namespace prism::encoding {
struct DirectRequest {
 Codec codec=Codec::H264;Container container=Container::MP4;
 int depth=8,width=1920,height=1080,fps=30,quality=12,backgroundMode=1;
 bool transparent=false,showText=false,backgroundImage=false,artwork=false,cpuGraphics=false;
};
std::string directRejection(const DirectRequest&);
int directQP(int quality);
int directQP(Codec,int quality);
std::vector<std::string> directInputArgs(Codec,int fps);
// Normalize AV1 low-overhead temporal units for the OBU demuxer.
std::vector<unsigned char> directPacket(Codec,std::span<const unsigned char>);
// Incremental FFmpeg -progress pipe:1 parser; final count must equal input.
class DirectMuxProgress {
 std::string tail_;
 int frame_=-1;bool ended_=false,invalid_=false;
 void line(std::string_view);
public:
 void feed(std::string_view);
 bool complete(int expected)const{return !invalid_&&ended_&&frame_==expected;}
};
std::string directDemuxer(Codec);
std::vector<std::string> directMuxArgs(Container,Codec);
}
