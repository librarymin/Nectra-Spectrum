#include "packing.hpp"
#include "parallel_rows.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
namespace prism::gpu {
namespace {
float unit(float x){return std::clamp(std::isfinite(x)?x:0.f,0.f,1.f);}
float positive(float x){return std::clamp(std::isfinite(x)?x:0.f,0.f,8192.f);}
float coord(float x){return std::clamp(std::isfinite(x)?x:0.f,-32768.f,32768.f);}
unsigned char byte(float x){return static_cast<unsigned char>(unit(x)*255+.5f);}
}
bool LayerView::valid()const{
 if(width<1||height<1||width>8192||height>8192)return false;
 const auto row=static_cast<std::size_t>(width)*4;
 return stride>=row&&bytes.size()>=row&&static_cast<std::size_t>(height-1)<=(bytes.size()-row)/stride;
}
LayerView view(const Layer& l){return {l.width,l.height,l.width>0?static_cast<std::size_t>(l.width)*4:0,l.rgba};}
void copyLayer(LayerView src,Layer& dst){
 if(!src.valid())throw std::invalid_argument("Invalid RGBA readback view");
 const auto row=static_cast<std::size_t>(src.width)*4;
 dst.width=src.width;dst.height=src.height;dst.rgba.resize(row*src.height);
 if(src.stride==row)std::memcpy(dst.rgba.data(),src.bytes.data(),dst.rgba.size());
 else for(int y=0;y<src.height;++y)std::memcpy(dst.rgba.data()+row*y,src.bytes.data()+src.stride*y,row);
}
std::vector<Instance> pack(const Scene& scene){
 if(scene.width<1||scene.height<1||scene.width>8192||scene.height>8192)throw std::invalid_argument("Invalid GPU surface dimensions");
 if(scene.objects.size()>100000)throw std::invalid_argument("Too many primitives");
 std::vector<Instance> result;result.reserve(scene.objects.size());
 for(auto& p:scene.objects){float kind=p.kind==Kind::Line?0.f:p.kind==Kind::Dot?1.f:p.kind==Kind::Ring?2.f:3.f;
  result.push_back({coord(p.from.x),coord(p.from.y),coord(p.to.x),coord(p.to.y),positive(p.radius),positive(p.width),positive(p.glow),kind,unit(p.color.r),unit(p.color.g),unit(p.color.b),unit(p.color.a)});}
 return result;
}
static float coverageAt(const Instance&i,float x,float y,bool cinematic){
 float dx=x-i.fromX,dy=y-i.fromY,half=i.kind==1?i.radius:i.width*.5f;
 if(i.kind==0){float vx=i.toX-i.fromX,vy=i.toY-i.fromY,len=vx*vx+vy*vy;float f=len>1e-8f?unit((dx*vx+dy*vy)/len):0;dx-=vx*f;dy-=vy*f;}
 float d=std::hypot(dx,dy);
 if(i.kind==3){float vx=i.toX-i.fromX,vy=i.toY-i.fromY,len=std::hypot(vx,vy),along=len>1e-5f?(dx*vx+dy*vy)/len:dx,across=len>1e-5f?(dx*vy-dy*vx)/len:dy;float u=std::abs(along-len*.5f)-len*.5f,v=std::abs(across)-half;d=half+std::hypot(std::max(u,0.f),std::max(v,0.f))+std::min(std::max(u,v),0.f);}if(i.kind==2)d=std::abs(d-i.radius);
 float a=cinematic?unit((half+.25f-d)*2.f):unit(half+.5f-d);if(i.glow>0&&d>=half){float t=unit(1-(d-half)/i.glow);a=std::max(a,t*t*.23f);}return a*i.alpha;
}
float coverage(const Instance&i,float x,float y){return coverageAt(i,x,y,false);}
float cinematicCoverage(const Instance&i,float x,float y){
 return .25f*(coverageAt(i,x-.125f,y-.375f,true)+coverageAt(i,x+.375f,y-.125f,true)+coverageAt(i,x-.375f,y+.125f,true)+coverageAt(i,x+.125f,y+.375f,true));
}
Layer referenceLayer(const Scene& s,unsigned workers){
 auto data=pack(s);Layer layer{s.width,s.height,std::vector<unsigned char>(static_cast<size_t>(s.width)*s.height*4,0)};
 parallelRows(s.width,s.height,workers,[&](int rowStart,int rowEnd){
 for(const auto&i:data){float pad=(i.kind==1?i.radius:i.width*.5f)+(i.kind==2?i.radius:0)+i.glow+1;float x2=(i.kind==0||i.kind==3)?i.toX:i.fromX,y2=(i.kind==0||i.kind==3)?i.toY:i.fromY;
  int minX=std::max(0,(int)std::floor(std::min(i.fromX,x2)-pad)),maxX=std::min(s.width-1,(int)std::ceil(std::max(i.fromX,x2)+pad)),minY=std::max(rowStart,(int)std::floor(std::min(i.fromY,y2)-pad)),maxY=std::min(rowEnd-1,(int)std::ceil(std::max(i.fromY,y2)+pad));
  if(minY>maxY||minX>maxX)continue;
  auto drawSpan=[&](int y,int l,int r){for(int x=l;x<=r;x++){float a=s.bloom.quality==1?cinematicCoverage(i,x+.5f,y+.5f):coverage(i,x+.5f,y+.5f);if(a<=0)continue;const auto j=(static_cast<size_t>(y)*s.width+x)*4;float inv=1-a;layer.rgba[j]=byte(i.red*a+layer.rgba[j]/255.f*inv);layer.rgba[j+1]=byte(i.green*a+layer.rgba[j+1]/255.f*inv);layer.rgba[j+2]=byte(i.blue*a+layer.rgba[j+2]/255.f*inv);layer.rgba[j+3]=byte(a+layer.rgba[j+3]/255.f*inv);}};
  if(i.kind!=2){for(int y=minY;y<=maxY;y++)drawSpan(y,minX,maxX);continue;}
  // Rings are sparse annuli: conservatively exclude the guaranteed empty interior and exterior.
  // Two extra pixels keep the exact original antialias/glow calculation at boundaries.
  float reach=i.width*.5f+std::max(.5f,i.glow)+2.f,outer=i.radius+reach,inner=std::max(0.f,i.radius-reach);
  for(int y=minY;y<=maxY;y++){
   float dy=y+.5f-i.fromY,dy2=dy*dy;
   if(dy2>outer*outer)continue;
   float ext=std::sqrt(std::max(0.f,outer*outer-dy2));
   int l=std::max(minX,int(std::floor(i.fromX-ext-.5f))),r=std::min(maxX,int(std::ceil(i.fromX+ext-.5f)));
   if(l>r)continue;
   if(dy2>=inner*inner){drawSpan(y,l,r);continue;}
   float hole=std::sqrt(std::max(0.f,inner*inner-dy2));
   int leftEnd=std::min(r,int(std::ceil(i.fromX-hole-.5f))),rightStart=std::max(l,int(std::floor(i.fromX+hole-.5f)));
   if(leftEnd>=rightStart-1)drawSpan(y,l,r);
   else{drawSpan(y,l,leftEnd);drawSpan(y,rightStart,r);}
  }
 }
 });
 return layer;
}
std::vector<unsigned char> straightRgba(const Layer& l){
 if(l.rgba.size()%4)throw std::invalid_argument("Invalid RGBA layer");
 auto out=l.rgba;
 for(size_t i=0;i<out.size();i+=4){unsigned a=out[i+3];for(int c=0;c<3;c++)out[i+c]=a?static_cast<unsigned char>(std::min(255u,(unsigned(out[i+c])*255u+a/2)/a)):0;}
 return out;
}
}
