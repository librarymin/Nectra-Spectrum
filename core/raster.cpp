#include "prism.hpp"
#include "design.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace prism {
std::vector<uint8_t> rasterize(const Scene& s){
 int w=s.width,h=s.height;if(w<1||h<1||w>8192||h>8192)throw std::invalid_argument("Invalid raster dimensions");std::vector<uint8_t> out(static_cast<size_t>(w)*h*3);
 auto byte=[](float x){return static_cast<uint8_t>(std::clamp(x,0.f,1.f)*255+.5f);};
 float size=static_cast<float>(std::min(w,h));
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){if(s.backgroundMode!=0){auto c=s.backgroundMode==1?s.background:animatedBackground(s,x+.5f,y+.5f);auto i=(static_cast<size_t>(y)*w+x)*3;out[i]=byte(c.r);out[i+1]=byte(c.g);out[i+2]=byte(c.b);continue;}float dx=(x-w*.5f)/size,dy=(y-h*.5f)/size,halo=.16f*std::max(0.f,1-std::sqrt(dx*dx+dy*dy)*1.5f),shade=.83f+.17f*std::max(0.f,1-(dx*dx+dy*dy));auto i=(static_cast<size_t>(y)*w+x)*3;out[i]=byte(s.background.r*shade+s.accent.r*halo);out[i+1]=byte(s.background.g*shade+s.accent.g*halo);out[i+2]=byte(s.background.b*shade+s.accent.b*halo);}
 for(const auto&p:s.objects){
  float half=p.kind==Kind::Dot?p.radius:p.width*.5f,rad=p.kind==Kind::Ring?p.radius:0,pad=half+rad+p.glow+2;
  float x2=isLine(p.kind)?p.to.x:p.from.x,y2=isLine(p.kind)?p.to.y:p.from.y;
  int x0=std::max(0,(int)std::floor(std::min(p.from.x,x2)-pad)),x1=std::min(w-1,(int)std::ceil(std::max(p.from.x,x2)+pad)),y0=std::max(0,(int)std::floor(std::min(p.from.y,y2)-pad)),y1=std::min(h-1,(int)std::ceil(std::max(p.from.y,y2)+pad));
  float vx=x2-p.from.x,vy=y2-p.from.y,len2=vx*vx+vy*vy;
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float dx=x+.5f-p.from.x,dy=y+.5f-p.from.y;
   if(p.kind==Kind::Line&&len2>0){float k=std::clamp((dx*vx+dy*vy)/len2,0.f,1.f);dx-=k*vx;dy-=k*vy;}
   float d=std::sqrt(dx*dx+dy*dy);
   if(p.kind==Kind::FlatLine){float len=std::sqrt(len2),along=len>1e-5f?(dx*vx+dy*vy)/len:dx,across=len>1e-5f?(dx*vy-dy*vx)/len:dy;float u=std::abs(along-len*.5f)-len*.5f,v=std::abs(across)-half;d=half+std::hypot(std::max(u,0.f),std::max(v,0.f))+std::min(std::max(u,v),0.f);}if(p.kind==Kind::Ring)d=std::abs(d-rad);float alpha=std::clamp(half+.5f-d,0.f,1.f);
   if(p.glow>0&&d>=half){float t=std::clamp(1-(d-half)/p.glow,0.f,1.f);alpha=std::max(alpha,t*t*.23f);}
   alpha*=std::clamp(p.color.a,0.f,1.f);if(alpha<=0)continue;auto i=(static_cast<size_t>(y)*w+x)*3;out[i]=byte(out[i]/255.f*(1-alpha)+p.color.r*alpha);out[i+1]=byte(out[i+1]/255.f*(1-alpha)+p.color.g*alpha);out[i+2]=byte(out[i+2]/255.f*(1-alpha)+p.color.b*alpha);}
 }
 return out;
}
}
