#include "encoding.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace prism::encoding;
void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
bool has(const std::vector<std::string>& a,std::string s){return std::find(a.begin(),a.end(),s)!=a.end();}
int main(){try{
 for(auto c:{Codec::H264,Codec::HEVC,Codec::AV1}){
  auto a=candidates(c,Mode::Auto,12),b=candidates(c,Mode::Nvenc,12),d=candidates(c,Mode::Cpu,12);
  require(a.size()==d.size()+1&&a[0].hardware,"Auto hardware first");require(b.size()==1&&b[0].hardware,"Explicit hardware only");
  for(auto& p:d)require(!p.hardware,"CPU only");
  auto mp4=outputArgs(c,Container::MP4,a[0]),mkv=outputArgs(c,Container::MKV,d[0]);
  require(has(mp4,"mp4")&&has(mp4,"+faststart")&&has(mp4,"aac"),"MP4 mux args");
  require(has(mkv,"matroska")&&!has(mkv,"+faststart")&&!has(mkv,"hvc1"),"MKV mux args");
  require(has(mp4,"hvc1")== (c==Codec::HEVC),"HEVC MP4 codec tag");
  require(has(mp4,"yuv420p")&&has(mkv,"yuv420p"),"8-bit chroma output");
 }
 auto a=candidates(Codec::AV1,Mode::Auto,24);
 require(a.size()==3&&a[0].encoder=="av1_nvenc"&&a[1].encoder=="libsvtav1"&&a[2].encoder=="libaom-av1","AV1 fallback order");
 require(candidates(Codec::HEVC,Mode::Cpu,6)[0].encoder=="libx265","HEVC CPU");
 require(candidates(Codec::H264,Mode::Cpu,6)[0].encoder=="libx264","H264 CPU");
 require(extension(Container::MKV)==".mkv"&&extension(Container::MP4)==".mp4","Extension");
 require(candidates(Codec::AV1,Mode::Cpu,6)[0].args!=candidates(Codec::AV1,Mode::Cpu,24)[0].args,"Quality");
 require(alphaCapable(Codec::PNG)&&alphaCapable(Codec::ProRes)&&!alphaCapable(Codec::AV1),"Alpha format compatibility");
 require(effectiveContainer(Codec::ProRes,Container::MP4)==Container::MOV&&effectiveContainer(Codec::PNG,Container::MP4)==Container::Sequence,"Special containers");
 require(candidates(Codec::PNG,Mode::Nvenc,12).empty(),"PNG CPU-only");
 auto png=outputArgs(Codec::PNG,Container::MP4,candidates(Codec::PNG,Mode::Cpu,12)[0],8,true);
 require(has(png,"rgba")&&has(png,"image2")&&has(png,"-an"),"Transparent PNG sequence");
 auto prores=outputArgs(Codec::ProRes,Container::MP4,candidates(Codec::ProRes,Mode::Cpu,12)[0],8,true);
 require(has(prores,"yuva444p10le")&&has(prores,"mov")&&has(prores,"pcm_s24le"),"Alpha ProRes MOV");
 auto hevc=outputArgs(Codec::HEVC,Container::MP4,candidates(Codec::HEVC,Mode::Cpu,12)[0],10);
 require(has(hevc,"yuv420p10le")&&has(hevc,"main10"),"HEVC Main10");
 auto av1=outputArgs(Codec::AV1,Container::MP4,candidates(Codec::AV1,Mode::Nvenc,12)[0],10);
 require(has(av1,"p010le"),"10-bit hardware format");
 std::cout<<"PASS: codec selection, strict mode, fallback order, container and quality args\n";
 }catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
