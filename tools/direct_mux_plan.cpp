#include "direct_plan.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
int main(int argc,char**argv){try{
 using namespace prism::encoding;
 if(argc==3&&std::string_view(argv[1])=="check"){
  DirectMuxProgress p;char buffer[137];while(std::cin.read(buffer,sizeof(buffer))||std::cin.gcount())p.feed({buffer,static_cast<std::size_t>(std::cin.gcount())});
  if(!p.complete(std::stoi(argv[2])))throw std::runtime_error("Mux count mismatch");return 0;
 }
 if(argc==4&&std::string_view(argv[1])=="obu"){
  std::ifstream in(argv[2],std::ios::binary);if(!in)throw std::runtime_error("Input open failed");
  std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)),{});
  auto output=directPacket(Codec::AV1,bytes);std::ofstream out(argv[3],std::ios::binary);
  out.write(reinterpret_cast<const char*>(output.data()),static_cast<std::streamsize>(output.size()));if(!out)throw std::runtime_error("Output write failed");return 0;
 }
 if(argc!=5||std::string_view(argv[1])!="args")throw std::invalid_argument("Usage: prism-native-mux-plan args codec container fps | check frames | obu input output");
 const std::string_view c=argv[2],f=argv[3];
 if((c!="h264"&&c!="hevc"&&c!="av1")||(f!="mp4"&&f!="mkv"))throw std::invalid_argument("Invalid codec/container");
 for(const auto& s:directInputArgs(codec(c),std::stoi(argv[4])))std::cout<<s<<'\n';
 std::cout<<"--\n";
 for(const auto& s:directMuxArgs(container(f),codec(c)))std::cout<<s<<'\n';
 return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
