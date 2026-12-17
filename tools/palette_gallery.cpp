#include "prism.hpp"
#include "design.hpp"
#include "bloom.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
 if(argc!=2){std::cerr<<"Usage: prism-palette-gallery output-directory\n";return 2;}
 const std::filesystem::path dir(argv[1]);std::filesystem::create_directories(dir);
 constexpr int w=480,h=270;
 for(int i=0;i<int(prism::designPresets.size());++i){
  prism::Settings p;p.showText=false;prism::applyDesignPreset(p,i);
  prism::Engine engine;prism::Scene scene;
  for(int f=0;f<=60;++f)scene=engine.frame(p,{},f/30.,w,h,true);
  auto layer=prism::gpu::applyBloom(prism::gpu::referenceLayer(scene),scene.bloom);
  auto background=scene;background.objects.clear();
  auto rgb=prism::rasterize(background);
  for(std::size_t k=0;k<rgb.size()/3;++k)
   for(int c=0;c<3;++c)rgb[k*3+c]=static_cast<unsigned char>(std::min(255u,unsigned(layer.rgba[k*4+c])+(unsigned(rgb[k*3+c])*(255-layer.rgba[k*4+3])+127)/255));
  std::ofstream out(dir/(std::to_string(i)+".ppm"),std::ios::binary);
  out<<"P6\n"<<w<<" "<<h<<"\n255\n";out.write(reinterpret_cast<const char*>(rgb.data()),rgb.size());
  if(!out){std::cerr<<"Write failed\n";return 1;}
  std::cout<<i<<": "<<prism::designPresets[i]<<'\n';
 }
}
