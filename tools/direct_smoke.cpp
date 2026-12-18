#include "native_encoder.hpp"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <cmath>
#include <algorithm>
int main(int argc,char** argv){try{
 if(argc!=3&&argc!=6)throw std::invalid_argument("Usage: prism-direct-smoke h264|hevc|av1 output [width height fps]");
 std::string codec=argv[1];if(codec!="h264"&&codec!="hevc"&&codec!="av1")throw std::invalid_argument("Codec must be h264, hevc or av1");
 prism::encoding::DirectRequest req;req.codec=prism::encoding::codec(codec);req.width=argc==6?std::stoi(argv[3]):640;req.height=argc==6?std::stoi(argv[4]):360;req.fps=argc==6?std::stoi(argv[5]):30;
 prism::gpu::DirectEncoder encoder(req);
 std::ofstream out(argv[2],std::ios::binary);if(!out)throw std::runtime_error("Output open failed");
 for(int i=0;i<req.fps*2;++i){prism::Scene s;s.width=req.width;s.height=req.height;s.backgroundMode=1;s.background={.05f,.07f,.12f,1};s.bloom={true,.65f,.25f,8};
  float w=float(req.width),h=float(req.height),scale=std::min(w,h)/360.f;
  s.objects.push_back({prism::Kind::Ring,{w*.5f,h*.5f},{},90*scale,3*scale,{.2f,.8f,1,1},6});
  float x=w*.5f+100*scale*std::cos(i*.12f),y=h*.5f+100*scale*std::sin(i*.12f);
  s.objects.push_back({prism::Kind::Dot,{x,y},{},13,0,{1,.25f,.1f,1},5});
  auto packet=encoder.encode(s);if(packet.empty())throw std::runtime_error("Empty packet");out.write(reinterpret_cast<char*>(packet.data()),packet.size());if(!out)throw std::runtime_error("Write failed");
 }
 encoder.finish();out.close();if(!out)throw std::runtime_error("Close failed");
 std::cout<<"PASS: "<<req.fps*2<<" native packets on "<<encoder.adapter()<<"\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
