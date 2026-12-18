#include "prism.hpp"
#include "design.hpp"
#include "motion.hpp"
#include "bloom.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char**argv){
 if(argc!=2){std::cerr<<"Usage: prism-optics-gallery output-directory\n";return 2;}
 std::filesystem::path dir(argv[1]);std::filesystem::create_directories(dir);
 constexpr int w=1280,h=720;
 for(int i=0;i<4;i++){
  prism::Settings p;prism::applyDesignPreset(p,12);prism::applyMotionPreset(p,2);prism::applyOpticsPreset(p,i);p.renderQuality=1;p.showText=false;
  prism::Engine e;prism::Scene s;
  for(int f=0;f<=69;f++)s=e.frame(p,{},f/30.,w,h,true);
  auto layer=prism::gpu::applyBloom(prism::gpu::referenceLayer(s),s.bloom);
  s.objects.clear();auto rgb=prism::rasterize(s);
  for(size_t j=0,k=0;j<rgb.size();j+=3,k+=4)for(int c=0;c<3;c++)rgb[j+c]=static_cast<unsigned char>(std::min(255u,unsigned(layer.rgba[k+c])+(unsigned(rgb[j+c])*(255-layer.rgba[k+3])+127)/255));
  std::ofstream out(dir/(std::to_string(i)+".ppm"),std::ios::binary);
  out<<"P6\n"<<w<<" "<<h<<"\n255\n";out.write(reinterpret_cast<const char*>(rgb.data()),static_cast<std::streamsize>(rgb.size()));if(!out)return 1;
 }
}
