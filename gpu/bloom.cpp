#include "bloom.hpp"
#include "parallel_rows.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <cstring>
#include <cstdint>
#include <utility>
namespace prism::gpu {
namespace {
using Pixel=std::array<float,4>;
float sat(float f){return std::clamp(std::isfinite(f)?f:0.f,0.f,1.f);}
struct Axis { int lo,hi;float f; };
Axis axis(float u,int size){float pos=u*size-.5f;int i=int(std::floor(pos));return {std::clamp(i,0,size-1),std::clamp(i+1,0,size-1),pos-i};}
Pixel sample(const Layer& l,const Axis& x,const Axis& y){
 const auto a=(static_cast<size_t>(y.lo)*l.width+x.lo)*4,b=(static_cast<size_t>(y.lo)*l.width+x.hi)*4,c=(static_cast<size_t>(y.hi)*l.width+x.lo)*4,d=(static_cast<size_t>(y.hi)*l.width+x.hi)*4;
 // Four all-zero interpolation taps are exactly transparent (including RGB).
 std::uint32_t pa,pb,pc,pd;
 std::memcpy(&pa,l.rgba.data()+a,4);std::memcpy(&pb,l.rgba.data()+b,4);
 std::memcpy(&pc,l.rgba.data()+c,4);std::memcpy(&pd,l.rgba.data()+d,4);
 if((pa|pb|pc|pd)==0)return {};
 Pixel out{};for(int k=0;k<4;k++){float top=l.rgba[a+k]+(l.rgba[b+k]-l.rgba[a+k])*x.f,bot=l.rgba[c+k]+(l.rgba[d+k]-l.rgba[c+k])*x.f;out[k]=(top+(bot-top)*y.f)/255.f;}return out;
}
void put(Layer& l,int x,int y,const Pixel& p){size_t i=(static_cast<size_t>(y)*l.width+x)*4;for(int k=0;k<4;k++)l.rgba[i+k]=static_cast<unsigned char>(sat(p[k])*255+.5f);}
Pixel extract(Pixel p,float threshold){float hi=std::min(1.f,threshold+.2f),v=sat((std::max({p[0],p[1],p[2]})-threshold)/std::max(.001f,hi-threshold));float f=v*v*(3-2*v);for(auto& k:p)k*=f;return p;}
Layer blur(const Layer& source,int w,int h,float dx,float dy,bool bright,float threshold,unsigned workers){
 constexpr float weights[5]={.06f,.24f,.4f,.24f,.06f};
 std::vector<std::array<Axis,5>> xs(w),ys(h);
 for(int x=0;x<w;x++)for(int i=0;i<5;i++)xs[x][i]=axis((x+.5f)/w+(i-2)*dx,source.width);
 for(int y=0;y<h;y++)for(int i=0;i<5;i++)ys[y][i]=axis((y+.5f)/h+(i-2)*dy,source.height);
 Layer out{w,h,std::vector<unsigned char>(static_cast<size_t>(w)*h*4)};
 parallelRows(w,h,workers,[&](int begin,int end){for(int y=begin;y<end;y++)for(int x=0;x<w;x++){Pixel p{};for(int i=0;i<5;i++){auto q=sample(source,xs[x][i],ys[y][i]);if(bright){if(q[0]==0&&q[1]==0&&q[2]==0)continue;q=extract(q,threshold);}for(int k=0;k<4;k++)p[k]+=q[k]*weights[i];}put(out,x,y,p);}});
 return out;
}
struct FloatLayer {int width,height;std::vector<Pixel> pixels;};
Pixel sample(const FloatLayer& l,const Axis& x,const Axis& y){
 auto get=[&](int a,int b)->const Pixel&{return l.pixels[static_cast<size_t>(b)*l.width+a];};
 const auto& a=get(x.lo,y.lo);const auto& b=get(x.hi,y.lo);const auto& c=get(x.lo,y.hi);const auto& d=get(x.hi,y.hi);
 Pixel out{};for(int k=0;k<4;k++){float top=a[k]+(b[k]-a[k])*x.f,bot=c[k]+(d[k]-c[k])*x.f;out[k]=top+(bot-top)*y.f;}return out;
}
template<class Source>FloatLayer wideBlur(const Source& source,int w,int h,float dx,float dy,bool bright,float threshold,unsigned workers){
 constexpr float weights[9]={.035f,.065f,.115f,.17f,.23f,.17f,.115f,.065f,.035f};
 std::vector<std::array<Axis,9>> xs(w),ys(h);
 for(int x=0;x<w;x++)for(int i=0;i<9;i++)xs[x][i]=axis((x+.5f)/w+(i-4)*dx,source.width);
 for(int y=0;y<h;y++)for(int i=0;i<9;i++)ys[y][i]=axis((y+.5f)/h+(i-4)*dy,source.height);
 FloatLayer out{w,h,std::vector<Pixel>(static_cast<size_t>(w)*h)};
 parallelRows(w,h,workers,[&](int begin,int end){for(int y=begin;y<end;y++)for(int x=0;x<w;x++){Pixel p{};for(int i=0;i<9;i++){auto q=sample(source,xs[x][i],ys[y][i]);if(bright)q=extract(q,threshold);for(int k=0;k<4;k++)p[k]+=q[k]*weights[i];}out.pixels[static_cast<size_t>(y)*w+x]=p;}});
 return out;
}
Layer cinematicBloom(Layer base,float radius,float threshold,float gain,unsigned workers){
 int w=(base.width+1)/2,h=(base.height+1)/2;
 auto first=wideBlur(base,w,h,radius*.5f/base.width,0,true,threshold,workers);
 auto second=wideBlur(first,w,h,0,radius*.5f/base.height,false,threshold,workers);
 std::vector<Axis> xs(base.width),ys(base.height);
 for(int x=0;x<base.width;x++)xs[x]=axis((x+.5f)/base.width,w);
 for(int y=0;y<base.height;y++)ys[y]=axis((y+.5f)/base.height,h);
 constexpr int bayer[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
 parallelRows(base.width,base.height,workers,[&](int begin,int end){for(int y=begin;y<end;y++)for(int x=0;x<base.width;x++){
  auto i=(static_cast<size_t>(y)*base.width+x)*4;if(base.rgba[i+3]==255)continue;
  auto halo=sample(second,xs[x],ys[y]);if(halo[3]<=0)continue;
  const float inv=1-base.rgba[i+3]/255.f,dither=(bayer[(y&3)*4+(x&3)]-7.5f)/(16.f*255.f);
  for(int k=0;k<4;k++)base.rgba[i+k]=static_cast<unsigned char>(sat(base.rgba[i+k]/255.f+sat(halo[k]*gain)*inv+dither)*255+.5f);
 }});
 return base;
}

}
Layer applyBloom(Layer base,const Bloom& b,unsigned workers){
 if(base.width<1||base.height<1||base.width>8192||base.height>8192||base.rgba.size()!=static_cast<size_t>(base.width)*base.height*4)throw std::invalid_argument("Invalid bloom layer");
 if(!b.enabled||!std::isfinite(b.strength)||b.strength<=0)return base;
 float radius=std::clamp(std::isfinite(b.radius)?b.radius:1.f,.5f,256.f),threshold=std::clamp(std::isfinite(b.threshold)?b.threshold:.28f,0.f,.95f),gain=std::clamp(b.strength,0.f,2.f)*2;
 if(b.quality==1)return cinematicBloom(std::move(base),radius,threshold,gain*1.35f,workers);
 int w=(base.width+1)/2,h=(base.height+1)/2;
 auto first=blur(base,w,h,radius*.5f/base.width,0,true,threshold,workers);
 auto second=blur(first,w,h,0,radius*.5f/base.height,false,threshold,workers);
 std::vector<Axis> xs(base.width),ys(base.height);for(int x=0;x<base.width;x++)xs[x]=axis((x+.5f)/base.width,w);for(int y=0;y<base.height;y++)ys[y]=axis((y+.5f)/base.height,h);
 parallelRows(base.width,base.height,workers,[&](int begin,int end){for(int y=begin;y<end;y++)for(int x=0;x<base.width;x++){auto i=(size_t(y)*base.width+x)*4;if(base.rgba[i+3]==255)continue;auto halo=sample(second,xs[x],ys[y]);if(halo[0]==0&&halo[1]==0&&halo[2]==0&&halo[3]==0)continue;float inv=1-base.rgba[i+3]/255.f;for(int k=0;k<4;k++)base.rgba[i+k]=static_cast<unsigned char>(sat(base.rgba[i+k]/255.f+sat(halo[k]*gain)*inv)*255+.5f);}});
 return base;
}
}
