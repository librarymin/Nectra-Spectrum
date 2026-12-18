#include "prism.hpp"
#include "design.hpp"
#include "motion.hpp"
#include "timeline.hpp"
#include "bloom.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace prism;
void req(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
int main(){try{
 Settings base;applyDesignPreset(base,12);base.renderQuality=1;
 Settings off=base;req(applyOpticsPreset(off,0),"Off preset");
 Engine a,b;Scene s,t;
 for(int i=0;i<30;i++){s=a.frame(base,{},i/30.,480,270,true);t=b.frame(off,{},i/30.,480,270,true);}
 req(gpu::referenceLayer(s).rgba==gpu::referenceLayer(t).rgba,"Off exact");
 Settings p=base;req(applyOpticsPreset(p,1)&&p.prismaticCore>0&&p.primary.r==base.primary.r&&p.sensitivity==base.sensitivity,"Independent optical preset");
 req(!applyOpticsPreset(p,4),"Invalid preset rejected");
 Engine c,d;for(int i=0;i<30;i++){s=c.frame(p,{},i/30.,480,270,true);t=d.frame(p,{},i/30.,480,270,true);}
 req(s.objects.size()>0&&gpu::referenceLayer(s).rgba==gpu::referenceLayer(t).rgba,"Deterministic optics");
 req(gpu::referenceLayer(s).rgba!=gpu::referenceLayer(b.frame(off,{},29/30.,480,270,true)).rgba,"Optics visible");
 // Compare equal time histories, no changes to FFT/envelope values or palette.
 Engine e,f;Settings max=base;max.opticalHalo=100;max.prismaticCore=100;max.particleDepth=100;max.echoTint=100;
 for(int i=0;i<45;i++){
  auto x=e.frame(base,{},i/30.,320,180,true),y=f.frame(max,{},i/30.,320,180,true);
  req(x.spectrum==y.spectrum&&x.peak==y.peak&&x.signals==y.signals,"No DSP change");
  req(y.objects.size()<7000,"Bounded optics count");
 }
 for(int style=0;style<10;style++){
  Settings x=max;x.style=static_cast<Style>(style);x.count=240;x.particleDensity=300;applyMotionPreset(x,2);
  Engine eng;for(int i=0;i<20;i++)s=eng.frame(x,{},i/30.,320,180,true);
  req(s.objects.size()<10000,"Bounded primitives all styles");
  for(auto& v:s.objects)req(std::isfinite(v.from.x)&&std::isfinite(v.from.y)&&std::isfinite(v.color.a)&&v.color.a>=0&&v.color.a<=1,"Valid primitive");
  auto layer=gpu::applyBloom(gpu::referenceLayer(s),s.bloom);
  for(size_t j=0;j<layer.rgba.size();j+=4)for(int k=0;k<3;k++)req(layer.rgba[j+k]<=layer.rgba[j+3],"Premultiplied alpha");
 }
 // Echo tint changes history colors only, and does not change number of ghosts.
 Scene frame;frame.width=320;frame.height=180;frame.center={160,90};frame.objects.push_back({Kind::Line,{40,40},{80,80},0,4,{1,0,0,1},0});
 Settings z;z.echoAmount=100;z.accent={0,0,1,1};MotionState echo1,echo2;
 s=frame;t=frame;echo1.apply(s,z,0,0);z.echoTint=100;echo2.apply(t,z,0,0);
 s=frame;t=frame;z.echoTint=0;echo1.apply(s,z,.2,0);z.echoTint=100;echo2.apply(t,z,.2,0);
 req(s.objects.size()==2&&t.objects.size()==2&&t.objects.front().color.b>s.objects.front().color.b&&t.objects.front().color.a==s.objects.front().color.a,"Tint only on echo");
 t=frame;echo2.apply(t,z,0,0);req(t.objects.size()==1,"Seek clears tinted echo");
 std::cout<<"PASS: optics presets, deterministic geometry, unchanged DSP, bounded styles, alpha and echo tint\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
