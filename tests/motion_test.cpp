#include "motion.hpp"
#include "packing.hpp"
#include "bloom.hpp"
#include "timeline.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace prism;
void req(bool v,const char* msg){if(!v)throw std::runtime_error(msg);}
Scene fixture(){
 Scene s;s.width=640;s.height=360;s.center={320,180};s.innerRadius=80;s.signals={.8f,.9f,.5f,.5f,.8f,1.f};
 for(int i=0;i<240;i++){float y=float(i%7)*50+10,x=float(i%40)*12+60;s.objects.push_back({Kind::Line,{x,y},{x+10,y+2},0,3,{.2f,.7f,1,1},1});}
 return s;
}
int main(){try{
 Settings p;MotionState m;auto a=fixture(),b=a;m.apply(b,p,0,0);
 req(gpu::referenceLayer(a).rgba==gpu::referenceLayer(b).rgba,"Off must be exact");
 p.motionZoom=100;p.motionShake=100;p.motionSpin=70;auto c=a;m.apply(c,p,.25,0);req(c.center.x!=a.center.x&&c.innerRadius>a.innerRadius&&c.objects[0].from.x!=a.objects[0].from.x,"Camera transform");
 p=Settings{};p.echoAmount=100;p.echoMs=500;m.reset();auto f=a;m.apply(f,p,0,0);req(f.objects.size()==240,"First history frame");
 f=a;m.apply(f,p,.13,0);req(f.objects.size()==480&&f.objects.front().color.a<1,"Echo from previous geometry");
 for(int i=2;i<100;i++){f=a;m.apply(f,p,i*.13,0);req(f.objects.size()<=240+384*4,"Bounded history");}
 f=a;m.apply(f,p,0,0);req(f.objects.size()==240,"Seek clears echo");
 f=a;f.width=800;m.apply(f,p,.13,0);req(f.objects.size()==240,"Resize clears echo");
 p=Settings{};p.glitchAmount=100;m.reset();f=a;m.apply(f,p,.1,0);req(f.objects.size()>240&&f.objects.size()<=496,"Glitch splits bounded");
 auto g=a;MotionState other;other.apply(g,p,.1,0);req(gpu::referenceLayer(f).rgba==gpu::referenceLayer(g).rgba,"Deterministic glitch");
 g=a;g.signals[5]=0;other.apply(g,p,.2,0);req(g.objects.size()==240,"No beat no glitch");
 auto original=p.primary;auto sensitivity=p.sensitivity;req(applyMotionPreset(p,2)&&p.particleMode==1&&p.echoAmount>0&&p.primary.r==original.r&&p.sensitivity==sensitivity,"Independent motion preset");req(!applyMotionPreset(p,9),"Invalid preset");
 for(int preset=0;preset<5;preset++){
  Settings x;applyMotionPreset(x,preset);Engine e1,e2;
  for(int i=0;i<90;i++){auto s=e1.frame(x,{},i/30.,640,360,true);auto t=e2.frame(x,{},i/30.,640,360,true);
   req(s.objects.size()==t.objects.size(),"Seeded particle determinism");
   req(s.objects.size()<6000,"Bounded engine geometry");
   for(auto& v:s.objects)req(std::isfinite(v.from.x)&&std::isfinite(v.from.y)&&std::isfinite(v.color.a)&&v.color.a>=0&&v.color.a<=1,"Finite geometry");
   if(i==89)req(gpu::referenceLayer(s).rgba==gpu::referenceLayer(t).rgba,"Identical same-timestamp output");
  }
 }
 // All ten styles, including the dense orb mesh, stay in the bounded
 // primitive contract with motion enabled.
 for(int style=0;style<10;style++){
  Settings x;applyMotionPreset(x,4);x.style=static_cast<Style>(style);x.count=240;Engine e;Scene f;
  for(int i=0;i<8;i++)f=e.frame(x,{},i/30.,320,180,true);
  req(!f.objects.empty()&&f.objects.size()<10000,"Motion style geometry limits");
  req(gpu::referenceLayer(f).rgba.size()==320*180*4,"Motion style raster");
 }
 // Ensure all modes compose through the existing multilayer/alpha path.
 Timeline tl;tl.append();Settings x;applyMotionPreset(x,3);LayeredEngine eng;
 Scene s;for(int i=0;i<30;i++)s=eng.frame(x,tl,{},i/30.,320,180,true);
 auto alpha=gpu::applyBloom(gpu::referenceLayer(s),s.bloom);req(alpha.rgba.size()==320*180*4,"Layered motion alpha render");
 std::cout<<"PASS: no-op equality, camera, bounded echo, seek/resize clear, deterministic beat glitch, 5 presets, particle determinism and layered alpha\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
