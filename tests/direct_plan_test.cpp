#include "direct_plan.hpp"
#include "native_encoder.hpp"
#include <stdexcept>
#include <iostream>
#include <algorithm>
using namespace prism::encoding;
void require(bool t,const char* s){if(!t)throw std::runtime_error(s);}
int main(){try{
 DirectRequest r;require(directRejection(r).empty(),"Default compatible");
 for(auto c:{Codec::H264,Codec::HEVC}){auto s=r;s.codec=c;require(directRejection(s).empty(),"Supported codec");auto a=directMuxArgs(Container::MP4,c);require(std::find(a.begin(),a.end(),"copy")!=a.end(),"Video must stream-copy");require((std::find(a.begin(),a.end(),"hvc1")!=a.end())==(c==Codec::HEVC),"MP4 codec tag");}
 for(auto c:{Codec::AV1,Codec::PNG,Codec::ProRes}){auto s=r;s.codec=c;require(!directRejection(s).empty(),"Unsupported codec accepted");}
 auto s=r;s.depth=10;require(!directRejection(s).empty(),"10 bit");s=r;s.showText=true;require(!directRejection(s).empty(),"Text");s=r;s.backgroundMode=2;require(!directRejection(s).empty(),"Gradient");s=r;s.backgroundImage=true;require(!directRejection(s).empty(),"Background image");s=r;s.artwork=true;require(!directRejection(s).empty(),"Artwork");s=r;s.transparent=true;require(!directRejection(s).empty(),"Alpha");s=r;s.cpuGraphics=true;require(!directRejection(s).empty(),"CPU graphics");s=r;s.width=3841;require(!directRejection(s).empty(),"Bad size");s=r;s.container=Container::MOV;require(!directRejection(s).empty(),"MOV");
 require(mode("direct")==Mode::Nvenc&&candidates(Codec::H264,mode("direct"),12).size()==1,"No silent software fallback");
 require(directQP(0)==23&&directQP(12)==19&&directQP(24)==15,"QP quality ordering");
 if(!prism::gpu::DirectEncoder::compiled()){bool rejected=false;try{prism::gpu::DirectEncoder enc(r);}catch(const std::runtime_error&){rejected=true;}require(rejected,"SDK stub must reject");}
 std::cout<<"PASS: native eligibility, codec/container restrictions, stream-copy mux, QP, strict fallback and SDK stub\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
