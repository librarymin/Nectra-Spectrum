#include "native_encoder.hpp"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <cmath>
int main(int argc,char** argv){try{
 if(argc!=3)throw std::invalid_argument("Usage: prism-direct-smoke h264|hevc output elementary stream");
 std::string codec=argv[1];if(codec!="h264"&&codec!="hevc")throw std::invalid_argument("Codec must be h264 or hevc");
 prism::encoding::DirectRequest req;req.codec=prism::encoding::codec(codec);req.width=640;req.height=360;req.fps=30;
 prism::gpu::DirectEncoder encoder(req);
 std::ofstream out(argv[2],std::ios::binary);if(!out)throw std::runtime_error("Output open failed");
 for(int i=0;i<60;++i){prism::Scene s;s.width=req.width;s.height=req.height;s.backgroundMode=1;s.background={.05f,.07f,.12f,1};s.bloom={true,.65f,.25f,8};
  s.objects.push_back({prism::Kind::Ring,{320,180},{},90,3,{.2f,.8f,1,1},6});
  float x=320+100*std::cos(i*.12f),y=180+100*std::sin(i*.12f);
  s.objects.push_back({prism::Kind::Dot,{x,y},{},13,0,{1,.25f,.1f,1},5});
  auto packet=encoder.encode(s);if(packet.empty())throw std::runtime_error("Empty packet");out.write(reinterpret_cast<char*>(packet.data()),packet.size());if(!out)throw std::runtime_error("Write failed");
 }
 encoder.finish();out.close();if(!out)throw std::runtime_error("Close failed");
 std::cout<<"PASS: 60 native packets on "<<encoder.adapter()<<"\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
