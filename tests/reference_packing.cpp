#include "packing.hpp"
#include <algorithm>
#include <cmath>
namespace prism::gpu {
namespace {unsigned char byte(float x){return static_cast<unsigned char>(std::clamp(std::isfinite(x)?x:0.f,0.f,1.f)*255+.5f);}}
Layer referenceLayerOriginal(const Scene& s){
 auto data=pack(s);Layer layer{s.width,s.height,std::vector<unsigned char>(static_cast<size_t>(s.width)*s.height*4,0)};
 for(const auto&i:data){float pad=(i.kind==1?i.radius:i.width*.5f)+(i.kind==2?i.radius:0)+i.glow+1;float x2=(i.kind==0||i.kind==3)?i.toX:i.fromX,y2=(i.kind==0||i.kind==3)?i.toY:i.fromY;
  int minX=std::max(0,(int)std::floor(std::min(i.fromX,x2)-pad)),maxX=std::min(s.width-1,(int)std::ceil(std::max(i.fromX,x2)+pad)),minY=std::max(0,(int)std::floor(std::min(i.fromY,y2)-pad)),maxY=std::min(s.height-1,(int)std::ceil(std::max(i.fromY,y2)+pad));
  for(int y=minY;y<=maxY;y++)for(int x=minX;x<=maxX;x++){float a=coverage(i,x+.5f,y+.5f);if(a<=0)continue;const auto j=(static_cast<size_t>(y)*s.width+x)*4;float inv=1-a;layer.rgba[j]=byte(i.red*a+layer.rgba[j]/255.f*inv);layer.rgba[j+1]=byte(i.green*a+layer.rgba[j+1]/255.f*inv);layer.rgba[j+2]=byte(i.blue*a+layer.rgba[j+2]/255.f*inv);layer.rgba[j+3]=byte(a+layer.rgba[j+3]/255.f*inv);}
 }
 return layer;
}
}
