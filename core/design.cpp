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
bool applyOpticsPreset(Settings& p,int i){
 if(i<0||i>=int(opticsPresets.size()))return false;
 constexpr float values[][4]={{0,0,0,0},{46,90,42,65},{82,38,95,85},{15,65,25,35}};
 p.opticalHalo=values[i][0];p.prismaticCore=values[i][1];p.particleDepth=values[i][2];p.echoTint=values[i][3];
 return true;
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
  {0xffc9a2,0xf89ebd,0xb2a5ec,0x211c36,1,0,0,2,105,38,18,35,20},
  {0xb8faff,0x66c8ff,0x5073e5,0x071526,1,0,0,0,100,46,25,38,18},
  {0xffd3e8,0xff80b7,0xbd7dff,0x211225,1,0,0,2,100,46,22,32,14},
  {0x4de9ef,0x247cdd,0x9d7dff,0x031022,2,0,0,2,100,46,30,45,16},
  {0xcaf8a1,0x62e8ba,0x209c91,0x061c1b,1,0,0,0,100,46,18,28,12},
  {0xffeed0,0xebc181,0xc48f4c,0x19130e,1,0,0,1,100,46,14,22,0},
  {0xffddd1,0xff6467,0xc51253,0x1b0710,3,0,0,2,100,46,24,35,14},
  {0x46ffe6,0x5097ff,0xef64ff,0x080b22,1,0,0,0,100,46,36,52,18},
  {0xf7faff,0xb9c5dc,0x7786a8,0x10141e,1,0,0,1,100,46,12,18,0},
  {0xf2ff9b,0xa7f24d,0x2ebc98,0x0d190c,2,0,0,0,100,46,22,30,14},
  {0xffe2bb,0xf7b1ad,0xc57aa4,0x29171c,1,0,0,1,100,46,16,24,0},
  {0xc25f4e,0xe09c60,0x704d91,0xfff5e9,1,0,0,1,100,46,0,0,0},
  {0x59459b,0x9476c2,0xc36996,0xf6f1ff,1,0,0,1,100,46,0,0,0}
 };
 static_assert(sizeof(list)/sizeof(list[0])==designPresets.size());
 const auto& v=list[i];p.primary=hex(v.a);p.middle=hex(v.m);p.accent=hex(v.b);p.background=hex(v.bg);
 p.colorMode=v.color;p.barCap=v.cap;p.barDirection=v.dir;p.backgroundMode=v.bgMode;p.barWidth=v.width;p.barGap=v.gap;p.glow=v.glow;p.bloomStrength=v.bloom;p.backgroundIntensity=v.background;p.gradientMid=50;p.gradientAngle=0;p.backgroundSpeed=55;p.postBloom=v.bloom>0;
 return true;
}
}
