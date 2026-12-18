#include "direct_plan.hpp"
#include "native_encoder.hpp"
#include <stdexcept>
#include <iostream>
#include <algorithm>
using namespace prism::encoding;
void require(bool t,const char* s){if(!t)throw std::runtime_error(s);}
int main(){try{
 DirectRequest r;require(directRejection(r).empty(),"Default compatible");
 for(auto c:{Codec::H264,Codec::HEVC,Codec::AV1}){auto s=r;s.codec=c;require(directRejection(s).empty(),"Supported codec");auto a=directMuxArgs(Container::MP4,c);require(std::find(a.begin(),a.end(),"copy")!=a.end(),"Video must stream-copy");require((std::find(a.begin(),a.end(),"hvc1")!=a.end())==(c==Codec::HEVC),"MP4 codec tag");}
 for(auto c:{Codec::PNG,Codec::ProRes}){auto s=r;s.codec=c;require(!directRejection(s).empty(),"Unsupported codec accepted");}
 auto s=r;s.depth=10;require(!directRejection(s).empty(),"10 bit");s=r;s.showText=true;require(!directRejection(s).empty(),"Text");s=r;s.backgroundMode=2;require(!directRejection(s).empty(),"Gradient");s=r;s.backgroundImage=true;require(!directRejection(s).empty(),"Background image");s=r;s.artwork=true;require(!directRejection(s).empty(),"Artwork");s=r;s.transparent=true;require(!directRejection(s).empty(),"Alpha");s=r;s.cpuGraphics=true;require(!directRejection(s).empty(),"CPU graphics");s=r;s.width=3841;require(!directRejection(s).empty(),"Bad size");s=r;s.container=Container::MOV;require(!directRejection(s).empty(),"MOV");
 require(mode("direct")==Mode::Nvenc&&candidates(Codec::H264,mode("direct"),12).size()==1,"No silent software fallback");
 require(directQP(0)==23&&directQP(12)==19&&directQP(24)==15,"QP quality ordering");
 require(directQP(Codec::AV1,24)==60&&directQP(Codec::AV1,0)==92,"AV1 native qindex scale");
 require(directInputArgs(Codec::AV1,60)==std::vector<std::string>{"-fflags","+genpts","-framerate","60","-f","obu"},"AV1 OBU demux rate");
 require(directInputArgs(Codec::HEVC,30)==std::vector<std::string>{"-fflags","+genpts","-r","30","-f","hevc"},"HEVC demux rate");
 const std::vector<unsigned char> obu{0x0a,1,0xff,0x32,2,0x11,0x22},withTd{0x12,0,0x0a,1,0xff,0x32,2,0x11,0x22};
 require(directPacket(Codec::AV1,obu)==withTd&&directPacket(Codec::AV1,withTd)==withTd,"AV1 temporal delimiter normalization");
 for(const std::vector<unsigned char>& bad:std::vector<std::vector<unsigned char>>{{},{0x32,5,1},{0x32,0x80},{0x12,1,0},{0x31,1,1},{0x0a,1,0}}){
  bool rejected=false;try{directPacket(Codec::AV1,bad);}catch(const std::exception&){rejected=true;}require(rejected,"Malformed OBU accepted");
 }
 DirectMuxProgress progress;progress.feed("frame=  2\nprogress=continue\nfra");progress.feed("me=120\r\nprogress=end\n");
 require(progress.complete(120)&&!progress.complete(119),"Exact final count");
 DirectMuxProgress incomplete;incomplete.feed("frame=120\nprogress=continue\n");require(!incomplete.complete(120),"Incomplete mux accepted");
 DirectMuxProgress backwards;backwards.feed("frame=100\nframe=99\nprogress=end\n");require(!backwards.complete(99),"Backwards count accepted");
 DirectMuxProgress malformed;malformed.feed("frame=12x\nprogress=end\n");require(!malformed.complete(12),"Malformed count accepted");
 if(!prism::gpu::DirectEncoder::compiled()){bool rejected=false;try{prism::gpu::DirectEncoder enc(r);}catch(const std::runtime_error&){rejected=true;}require(rejected,"SDK stub must reject");}
 std::cout<<"PASS: native eligibility, codec/container restrictions, stream-copy mux, QP, strict fallback and SDK stub\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
