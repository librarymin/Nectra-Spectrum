#include "prism.hpp"
#include "design.hpp"
#include "bloom.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
 if(argc!=2){std::cerr<<"Usage: prism-quality-gallery output-directory\n";return 2;}
 const std::filesystem::path dir(argv[1]);std::filesystem::create_directories(dir);
 constexpr int w=1280,h=720;
 for(int index:{0,7,12}){
  prism::Settings settings;settings.showText=false;prism::applyDesignPreset(settings,index);
  prism::Engine engine;prism::Scene scene;
  for(int f=0;f<=60;++f)scene=engine.frame(settings,{},f/30.,w,h,true);
  auto bg=scene;bg.objects.clear();const auto background=prism::rasterize(bg);
  for(int q=0;q<=1;q++){
   scene.bloom.quality=q;auto fg=prism::gpu::applyBloom(prism::gpu::referenceLayer(scene),scene.bloom);
   auto rgb=background;
   for(std::size_t k=0;k<rgb.size()/3;++k)for(int c=0;c<3;++c)rgb[k*3+c]=static_cast<unsigned char>(std::min(255u,unsigned(fg.rgba[k*4+c])+(unsigned(rgb[k*3+c])*(255-fg.rgba[k*4+3])+127)/255));
   std::ofstream out(dir/(std::to_string(index)+"-"+std::to_string(q)+".ppm"),std::ios::binary);
   out<<"P6\n"<<w<<" "<<h<<"\n255\n";out.write(reinterpret_cast<const char*>(rgb.data()),rgb.size());
   if(!out)return 1;
  }
 }
}
