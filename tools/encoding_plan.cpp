#include "encoding.hpp"
#include <iostream>
#include <stdexcept>
int main(int argc,char** argv){
 if(argc<6||argc>8){std::cerr<<"Usage: prism-encoding-plan h264|hevc|av1|prores|png auto|cpu|nvenc mp4|mkv quality candidate-index [8|10] [0|1 alpha]\n";return 2;}
 try{
  using namespace prism::encoding;
  auto c=codec(argv[1]);auto f=container(argv[3]);auto options=candidates(c,mode(argv[2]),std::stoi(argv[4]));auto i=std::stoi(argv[5]);
  if(i<0||i>=int(options.size()))return 2;
  for(auto& a:outputArgs(c,f,options[i],argc>6?std::stoi(argv[6]):8,argc>7&&std::string(argv[7])=="1"))std::cout<<a<<'\n';
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}
