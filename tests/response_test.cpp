#include "prism.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
void req(bool b,const char* m){if(!b)throw std::runtime_error(m);}
int main(){try{
 using namespace prism;
 for(int p=1;p<=3;p++){
  auto low=reactionShape(60,p),high=reactionShape(8000,p);
  req(low.release>high.release&&low.attack>high.attack,"Frequency shaping");
 }
 req(reactionShape(800,2).attack<reactionShape(800,3).attack,"Impact faster than Fluid");
 req(reactionShape(800,0).attack==1&&reactionShape(800,0).release==1,"Original response");
 TransientEnvelope tr;req(tr.update(0,.02f)==0,"Silent transient");
 req(tr.update(.8f,.02f)>.5f,"Attack transient");
 for(int i=0;i<120;i++)tr.update(.8f,1.f/60);
 req(tr.update(.8f,1.f/60)<.001f,"Sustained tone settles");
 req(tr.update(0,.03f)==0,"No release transient");
 std::array<float,fftSize/2> silent,loud;silent.fill(-120);loud.fill(-30);
 DynamicsConfig a,b;a.autoGain=b.autoGain=false;a.responseProfile=2;b.responseProfile=3;
 a.transientAmount=b.transientAmount=0;
 SpectrumDynamics impact,fluid;
 auto x=impact.update(loud,144,true,1.f/60,a,-18);
 auto y=fluid.update(loud,144,true,1.f/60,b,-18);
 req(x.levels[36]>y.levels[36],"Impact pulse rise");
 for(int i=0;i<120;i++){x=impact.update(loud,144,true,1.f/60,a,-18);y=fluid.update(loud,144,true,1.f/60,b,-18);}
 x=impact.update(silent,144,true,.1f,a,-100);y=fluid.update(silent,144,true,.1f,b,-100);
 req(x.levels[36]<y.levels[36],"Fluid release tail");
 for(int i=1;i<144;i++)req(std::abs(x.levels[i]-x.levels[144-i])<1e-5f,"Mirrored response");
 DynamicsConfig boost=a;boost.transientAmount=100;
 SpectrumDynamics d,e;
 x=d.update(loud,144,true,.02f,a,-18);y=e.update(loud,144,true,.02f,boost,-18);
 req(y.levels[36]>x.levels[36],"Transient slider works");
 Analysis input;input.db=loud;input.wave.fill(.1f);Settings p;p.responseProfile=2;p.transientAmount=100;
 Engine engine;
 for(int i=0;i<30;i++){auto s=engine.frameAnalyzed(p,input,i/60.,240,180);
  req(s.peak<.9951f&&std::isfinite(s.peak),"Bounded spectrum");
  for(float v:s.transients)req(v>=0&&v<=1,"Bounded flux");
 }
 input.db=silent;input.wave.fill(0);
 auto seek=engine.frameAnalyzed(p,input,3,240,180);
 req(seek.peak==0&&seek.transients[0]==0,"Seek state cleared");
 p.responseProfile=3;
 auto changed=engine.frameAnalyzed(p,input,3.01,240,180);
 req(changed.peak==0,"Profile state cleared");
 p.enhanced=false;p.responseProfile=2;Engine legacy,original;Settings q=p;q.responseProfile=0;
 input.db=loud;input.wave.fill(.1f);
 auto l=legacy.frameAnalyzed(p,input,0,240,180),r=original.frameAnalyzed(q,input,0,240,180);
 req(l.spectrum==r.spectrum&&l.signals==r.signals,"Legacy ignores profile");
 std::cout<<"PASS: adaptive envelopes, transient emphasis, mirror symmetry, bounded output, seek and legacy\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
