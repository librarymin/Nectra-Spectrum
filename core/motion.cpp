#include "motion.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace prism {
namespace {
float finite(float x,float lo,float hi,float fallback=0){return std::clamp(std::isfinite(x)?x:fallback,lo,hi);}
float unit(float x){return finite(x/100,0,1);}
void shift(Primitive& p,float dx){p.from.x+=dx;if(isLine(p.kind))p.to.x+=dx;}
uint32_t hash(uint32_t n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
}
bool applyMotionPreset(Settings& p,int index){
 if(index<0||index>=int(motionPresets.size()))return false;
 struct Profile{int mode;float life,size,zoom,shake,spin,echo,ms,glitch;};
 constexpr Profile profiles[]={
  {0,100,100,0,0,0,0,500,0},
  {0,125,100,22,8,10,35,650,0},
  {1,155,125,35,8,38,46,520,0},
  {3,100,185,72,52,0,60,360,12},
  {2,105,90,32,30,-12,34,260,82}
 };
 auto v=profiles[index];p.particleMode=v.mode;p.particleLife=v.life;p.particleSize=v.size;p.motionZoom=v.zoom;p.motionShake=v.shake;p.motionSpin=v.spin;p.echoAmount=v.echo;p.echoMs=v.ms;p.glitchAmount=v.glitch;return true;
}
void MotionState::reset(){history.clear();last=-1;width=height=0;}
void MotionState::apply(Scene& scene,const Settings& p,double seconds,size_t spectrumStart){
 if(!std::isfinite(seconds)||seconds<0){reset();return;}
 if(width!=scene.width||height!=scene.height||(last>=0&&(seconds<last||seconds-last>.6)))reset();
 width=scene.width;height=scene.height;last=seconds;
 float zoom=unit(p.motionZoom),shake=unit(p.motionShake),spin=finite(p.motionSpin/100,-1,1),echo=unit(p.echoAmount),glitch=unit(p.glitchAmount);
 if(echo<=0)history.clear();
 if(zoom==0&&shake==0&&spin==0&&echo==0&&glitch==0)return; // byte-identical legacy geometry
 const float size=float(std::min(scene.width,scene.height));
 const float beat=p.enhanced&&p.responseProfile>0?std::max(finite(scene.signals[5],0,1),.65f*finite(scene.transients[0],0,1)):finite(scene.signals[5],0,1),bass=finite(scene.signals[1],0,1),energy=finite(scene.signals[4],0,1);
 if(zoom>0||shake>0||spin!=0){
  const float scale=1+zoom*(.055f*bass+.085f*beat);
  const double angle=std::remainder(seconds*spin*.7,2*std::numbers::pi);
  const float cs=float(std::cos(angle)),sn=float(std::sin(angle));
  const float kick=shake*size*.018f*beat;
  const Vec origin=scene.center,center{origin.x+kick*float(std::sin(seconds*71)),origin.y+kick*float(std::cos(seconds*53))};
  auto map=[&](Vec v){float x=(v.x-origin.x)*scale,y=(v.y-origin.y)*scale;return Vec{center.x+x*cs-y*sn,center.y+x*sn+y*cs};};
  for(auto& v:scene.objects){v.from=map(v.from);if(isLine(v.kind))v.to=map(v.to);v.radius*=scale;v.width*=scale;v.glow*=scale;}
  scene.center=center;scene.innerRadius*=scale;
 }
 spectrumStart=std::min(spectrumStart,scene.objects.size());
 // Echo uses only spectrum geometry, not recursive copies or particle history.
 // Maximum 4 snapshots x 384 primitives per layer; oldest before current.
 std::vector<Primitive> ghosts;
 if(echo>0&&spectrumStart<scene.objects.size()){
  const double duration=finite(p.echoMs,100,1000,500)/1000.;
  std::erase_if(history,[&](const Sample& h){return seconds-h.t>duration;});
  for(const auto& h:history){
   double age=seconds-h.t;if(age<=.001)continue;
   float decay=float(1-age/duration),alpha=echo*.52f*decay*decay;
   for(auto v:h.geometry){
    const float tint=unit(p.echoTint)*(1-decay);
    if(tint>0){
     v.color.r+= (p.accent.r-v.color.r)*tint;
     v.color.g+= (p.accent.g-v.color.g)*tint;
     v.color.b+= (p.accent.b-v.color.b)*tint;
    }
    v.color.a*=alpha;v.glow*=.4f;ghosts.push_back(v);
   }
  }
  const double interval=std::max(.025,duration/4);
  if(history.empty()||seconds-history.back().t>=interval-1e-6){
   Sample h{seconds,{}};size_t count=scene.objects.size()-spectrumStart,stride=(count+383)/384;
   h.geometry.reserve(std::min<size_t>(count,384));
   for(size_t i=spectrumStart;i<scene.objects.size();i+=stride)h.geometry.push_back(scene.objects[i]);
   history.push_back(std::move(h));if(history.size()>4)history.erase(history.begin());
  }
 }else if(spectrumStart==scene.objects.size())history.clear();
 // Brief, local geometry splits near beat transients. No whole-screen flash.
 float glitchBeat=p.enhanced&&p.responseProfile>0?std::max(beat,.65f*finite(scene.transients[2],0,1)):beat;
 float amount=glitch*std::max(0.f,(glitchBeat-.20f)/.80f)*(.65f+.35f*energy);
 if(amount>.025f&&spectrumStart<scene.objects.size()){
  const auto tick=uint32_t(std::fmod(std::floor(seconds*12),4294967296.0));
  const int band=int(hash(tick)%7);
  size_t added=0;
  for(size_t i=spectrumStart;i<scene.objects.size()&&added<256;i++){
   const auto& src=scene.objects[i];
   float midY=isLine(src.kind)?(src.from.y+src.to.y)*.5f:src.from.y;
   int row=std::clamp(int(midY/std::max(1,scene.height)*7),0,6);
   if(row!=band&&row!=(band+2)%7)continue;
   float dx=size*.045f*amount*((hash(tick+uint32_t(i))&1)?1.f:-1.f);
   auto red=src,blue=src;shift(red,dx);shift(blue,-dx);
   red.color={1,.22f,.48f,src.color.a*amount*.90f};blue.color={.20f,.82f,1,src.color.a*amount*.75f};
   red.glow*=.25f;blue.glow*=.25f;ghosts.push_back(red);ghosts.push_back(blue);shift(scene.objects[i],dx*.55f);added+=2;
  }
 }
 if(!ghosts.empty())scene.objects.insert(scene.objects.begin(),ghosts.begin(),ghosts.end());
}
}
