#include "prism.hpp"
#include "design.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace prism {
namespace {
float unit(float v){return std::clamp(std::isfinite(v)?v:0.f,0.f,1.f);}
Color blend(Color a,Color b,float f){f=unit(f);return {a.r+(b.r-a.r)*f,a.g+(b.g-a.g)*f,a.b+(b.b-a.b)*f,a.a+(b.a-a.a)*f};}
Color hex(unsigned value){return {float((value>>16)&255)/255,float((value>>8)&255)/255,float(value&255)/255,1};}
Color gradient(const Settings& p,float t){
 const float m=std::clamp(p.gradientMid/100,.1f,.9f);t=unit(t);
 return t<=m?blend(p.primary,p.middle,t/m):blend(p.middle,p.accent,(t-m)/(1-m));
}
}
Color designColor(const Settings& p,float angle,float freq,float level){
 float u=angle+p.gradientAngle*std::numbers::pi_v<float>/180;
 switch(p.colorMode){
 case 1:return gradient(p,(std::sin(u)+1)*.5f); // seamless across ring
 case 2:return gradient(p,freq);
 case 3:return gradient(p,level);
 default:return blend(p.primary,p.accent,(std::sin(u)+1)*.5f);
 }
}
float barThickness(float original,float pitch,float widthPercent,float gapPercent){
 return std::max(.35f,std::min(original*std::clamp(widthPercent/100,.2f,2.5f),pitch*(1-std::clamp(gapPercent/100,0.f,.9f))));
}
Color animatedBackground(const Scene& s,float x,float y){
 float distance=std::hypot(x-s.backgroundCenter.x,y-s.backgroundCenter.y)/std::max(1.f,float(std::min(s.width,s.height))*.8f);
 return blend(s.background,s.accent,unit(1-distance)*unit(s.backgroundGlow));
}
bool applyDesignPreset(Settings& p,int i){
 if(i<0||i>=int(designPresets.size()))return false;
 struct Preset{unsigned a,m,b,bg;int color,cap,dir,bgMode;float width,gap,glow,bloom,background;};
 static constexpr Preset list[]={
  {0x85f7da,0x76cbeb,0x7695ff,0x080f1d,0,0,0,0,100,46,38,55,18},
  {0x5495e4,0x9bb6fc,0xbc8bdc,0xf5f9ff,1,0,0,2,115,35,6,10,17},
  {0xffb461,0xff765d,0xe94486,0x1d0c13,3,1,0,2,120,30,20,35,13},
  {0x99a0ff,0xc7a7ff,0xff8acc,0x140c29,1,0,2,2,90,50,25,45,16},
  {0x263345,0x53647e,0x8293ad,0xf9fafc,2,1,1,1,100,40,0,0,0},
  {0xffc9a2,0xf89ebd,0xb2a5ec,0x211c36,1,0,0,2,105,38,18,35,20}
 };
 const auto& v=list[i];p.primary=hex(v.a);p.middle=hex(v.m);p.accent=hex(v.b);p.background=hex(v.bg);
 p.colorMode=v.color;p.barCap=v.cap;p.barDirection=v.dir;p.backgroundMode=v.bgMode;p.barWidth=v.width;p.barGap=v.gap;p.glow=v.glow;p.bloomStrength=v.bloom;p.backgroundIntensity=v.background;p.gradientMid=50;p.gradientAngle=0;p.backgroundSpeed=55;p.postBloom=v.bloom>0;
 return true;
}
}
