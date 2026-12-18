#include "prism.hpp"
#include "design.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
namespace prism {
constexpr float pi=std::numbers::pi_v<float>,tau=2*pi;
float clamp(float x,float l=0,float h=1){return std::clamp(std::isfinite(x)?x:l,l,h);}
Color mix(Color a,Color b,float t){return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t,a.a+(b.a-a.a)*t};}
Color opacity(Color c,float v){c.a*=v;return c;}
Vec polar(Vec c,float angle,float r){return {c.x+std::cos(angle)*r,c.y+std::sin(angle)*r};}
Settings::Settings(){graph={Route{Source::Full,.70f},Route{Source::Sub,.48f},Route{Source::Treble,.54f},Route{Source::Beat,.45f},Route{Source::Bass,.60f},Route{Source::Mid,.12f},Route{Source::None,.15f},Route{Source::None,.24f}};}
float softPeak(float x){x=std::max(0.f,x);return x<=.65f?x:.65f+.5f*(1-std::exp(-(x-.65f)/.5f));}
float routeValue(const Route& r,const Analysis& a){auto i=static_cast<int>(r.source);return i>=0&&i<6?clamp(r.strength)*a.signals[i]:0;}
FFT::FFT(){for(int i=0;i<fftSize;i++){int r=0,k=i;for(int b=0;b<12;b++){r=(r<<1)|(k&1);k>>=1;}rev[i]=r;window[i]=.42-.5*std::cos(tau*i/fftSize)+.08*std::cos(2*tau*i/fftSize);}for(int i=0;i<fftSize/2;i++){cos[i]=std::cos(-tau*i/fftSize);sin[i]=std::sin(-tau*i/fftSize);}}
void FFT::analyze(std::span<const float> samples,std::int64_t center,Analysis& a){
 for(int i=0;i<fftSize;i++){auto j=center-fftSize/2+i;float v=(j>=0&&j<static_cast<int64_t>(samples.size()))?samples[static_cast<size_t>(j)]:0;v=std::isfinite(v)?v:0;a.wave[i]=v;re[rev[i]]=v*window[i];im[rev[i]]=0;}
 for(int len=2;len<=fftSize;len*=2){int half=len/2,step=fftSize/len;for(int base=0;base<fftSize;base+=len)for(int j=0;j<half;j++){int k=j*step,l=base+j,r=l+half;double tr=re[r]*cos[k]-im[r]*sin[k],ti=re[r]*sin[k]+im[r]*cos[k],ar=re[l],ai=im[l];re[l]=ar+tr;im[l]=ai+ti;re[r]=ar-tr;im[r]=ai-ti;}}
 for(int i=0;i<fftSize/2;i++)a.db[i]=static_cast<float>(std::max(-100.,20*std::log10(std::max(1e-8,std::hypot(re[i],im[i])/fftSize))));
}
void Engine::reset(){analysis={};levels.clear();dynamics.reset();reactiveFlux={};lastResponseProfile=0;previousTime=-1;average=previousEnergy=beat=phase=shockDelay=carry=0;lastBeat=-100;intervals.clear();particles.clear();waves.clear();rng=1;motion.reset();particleModeLast=0;particleW=particleH=0;}
float Engine::random(){rng=1664525u*rng+1013904223u;return (rng>>8)*(1.0f/16777216);}
Scene Engine::frame(const Settings& p,std::span<const float> pcm,double seconds,int w,int h,bool demo){
 if(!std::isfinite(seconds)||std::abs(seconds)>86400)throw std::invalid_argument("Invalid frame time");
 if(!fft)fft=std::make_unique<FFT>();
 Analysis input;fft->analyze(pcm,static_cast<int64_t>(seconds*sampleRate),input);
 return frameAnalyzed(p,input,seconds,w,h,demo);
}
Scene Engine::frameAnalyzed(const Settings& p,const Analysis& input,double seconds,int w,int h,bool demo){
 if(w<1||h<1||w>8192||h>8192)throw std::invalid_argument("Invalid dimensions");
 if(!std::isfinite(seconds)||std::abs(seconds)>86400)throw std::invalid_argument("Invalid frame time");
 const int profile=p.enhanced?std::clamp(p.responseProfile,0,3):0;
 float t=static_cast<float>(seconds);if(profile!=lastResponseProfile||p.enhanced!=lastEnhanced||(previousTime>=0&&(t<previousTime||t-previousTime>.6f)))reset();lastEnhanced=p.enhanced;lastResponseProfile=profile;float dt=previousTime<0?1.f/30:clamp(t-previousTime,0,.1f);previousTime=t;
 // Preserve per-layer envelope, onset, BPM, particles and motion history.
 analysis.db=input.db;analysis.wave=input.wave;
 auto band=[&](float low,float high){int l=std::max(1,(int)std::ceil(low*fftSize/sampleRate)),r=std::min(fftSize/2-1,(int)std::floor(high*fftSize/sampleRate));float sum=0,peak=0;int n=0;for(int i=l;i<=r;i++){float v=clamp((analysis.db[i]+82)/62);sum+=v*v;peak=std::max(peak,v);n++;}return n?.72f*std::sqrt(sum/n)+.28f*peak:0.f;};
 std::array<float,6> raw{band(20,70),band(70,250),band(250,2000),band(2000,16000),0,0};
 if(demo){raw[0]=.34f+.32f*std::pow(std::max(0.f,std::cos(t*tau*2)),4);raw[1]=.45f+.3f*std::pow(std::sin(t*4.7f),2);raw[2]=.36f+.24f*std::pow(std::sin(t*2.2f+.4f),2);raw[3]=.29f+.35f*std::pow(std::sin(t*6.3f),4);}
 std::array<float,3> transients{};
 if(profile){
  const float amount=std::isfinite(p.transientAmount)?clamp(p.transientAmount/100):0;
  transients={reactiveFlux[0].update(.6f*raw[0]+.4f*raw[1],dt)*amount,
              reactiveFlux[1].update(raw[2],dt)*amount,reactiveFlux[2].update(raw[3],dt)*amount};
 }
 raw[4]=.22f*raw[0]+.28f*raw[1]+.32f*raw[2]+.18f*raw[3];
 float e=.55f*raw[0]+.35f*raw[1]+.10f*raw[2];average=average*std::exp(-dt/.6f)+e*(1-std::exp(-dt/.6f));analysis.onset=(e>std::max(.16f,average*1.14f)&&e-previousEnergy>.018f&&t-lastBeat>.23f);previousEnergy=e;
 if(analysis.onset){float gap=t-lastBeat;if(gap>.3f&&gap<1.15f){intervals.push_back(gap);if(intervals.size()>12)intervals.erase(intervals.begin());if(intervals.size()>=4){auto v=intervals;std::sort(v.begin(),v.end());analysis.bpm=60/v[v.size()/2];}}lastBeat=t;beat=1;}
 beat*=std::exp(-dt/.16f);raw[5]=beat;for(int i=0;i<6;i++){
  if(profile&&i<5){constexpr float hz[]={40,130,800,8000,800};auto s=reactionShape(hz[i],profile);analysis.signals[i]=envelope(analysis.signals[i],raw[i],dt,55*s.attack,220*s.release);}
  else {float alpha=1-std::exp(-dt/(raw[i]>analysis.signals[i]?.055f:.22f));analysis.signals[i]+=alpha*(raw[i]-analysis.signals[i]);}
 }
 std::array<float,8> fx{};for(size_t i=0;i<fx.size();i++)fx[i]=routeValue(p.graph[i],analysis);
 phase=std::fmod(phase+dt*fx[5]*1.8f,tau);
 const int n=std::clamp(p.count,48,240);if(levels.size()!=static_cast<size_t>(n))levels.assign(n,0);
 float gainDb=0;
 const float smoothing=std::pow(clamp(p.smooth/100,0,.94f),dt*30),sens=clamp(p.sensitivity/95,0,3);
 if(p.enhanced&&!demo){
  double energy=0;for(float v:analysis.wave)energy+=double(v)*v;
  float rmsDb=static_cast<float>(10*std::log10(std::max(1e-12,energy/fftSize)));
  auto result=dynamics.update(analysis.db,n,p.mirror,dt,{p.sensitivity,p.headroom,p.attackMs,p.releaseMs,p.noiseFloor,p.spectralTilt,p.autoGain,profile,p.transientAmount},rmsDb);
  levels=std::move(result.levels);gainDb=result.gainDb;
 }else{
  for(int i=0;i<n;i++){float q=p.mirror?1-std::abs(2.f*i/n-1):float(i)/n,f=38*std::pow(15000.f/38,q),k=f*fftSize/sampleRate;int lo=(int)k,hi=std::min(fftSize/2-1,lo+1);float db=analysis.db[lo]+(analysis.db[hi]-analysis.db[lo])*(k-lo);
   float x=std::pow(clamp((db+78)/(58+clamp(p.headroom,0,30))),1.5f)*sens;
   if(demo)x=(.13f+.36f*std::pow(std::max(0.f,std::sin(q*18+t*2.4f)),2)+.22f*std::pow(std::max(0.f,std::sin(q*43-t*1.7f)),3))*(.45f+.55f*(1-q))*sens;
   auto shape=reactionShape(f,profile);levels[i]=p.enhanced?envelope(levels[i],x,dt,p.attackMs*shape.attack,p.releaseMs*shape.release):levels[i]*smoothing+clamp(x,0,4)*(1-smoothing);}
 }
 float scale=p.graph[0].source==Source::None?0:clamp(p.graph[0].strength)*(.75f+1.1f*analysis.signals[std::clamp(static_cast<int>(p.graph[0].source),0,5)]);
 std::vector<float> a(n);for(int i=0;i<n;i++)a[i]=p.enhanced?boundedPeak(levels[i]*scale):softPeak(levels[i]*scale);
 Scene scene;scene.width=w;scene.height=h;scene.background=p.background;scene.primary=p.primary;scene.accent=p.accent;scene.signals=analysis.signals;scene.transients=transients;scene.bpm=analysis.bpm;scene.peak=*std::max_element(a.begin(),a.end())/(p.enhanced?1.f:1.15f);scene.gainDb=gainDb;scene.spectrum=a;if(!p.enhanced)for(float& v:scene.spectrum)v/=1.15f;
 float s=static_cast<float>(std::min(w,h)),zoom=1+fx[6]*.1f,r=std::min(s*.42f,s*clamp(p.radius,15,38)/100*(1+fx[1]*.14f)*zoom);
 float bar=std::max(0.f,std::min(s*.145f,(s*.47f-r)/(p.enhanced?1.f:1.15f)))*clamp(p.barLength/100,.25f,1);
 Vec c{w*.5f+std::sin(t*53)*fx[6]*s*.005f,h*.5f+std::cos(t*41)*fx[6]*s*.005f};scene.center=c;scene.innerRadius=r*.9f;
 scene.backgroundMode=p.backgroundMode;
 float speed=clamp(p.backgroundSpeed/100,0,2),backgroundMotion=t*.45f*speed;
 scene.backgroundCenter={w*.5f+std::sin(backgroundMotion)*w*.18f,h*.5f+std::cos(backgroundMotion*.77f)*h*.18f};
 scene.backgroundGlow=clamp(p.backgroundIntensity/100)*(0.7f+fx[1]*.3f);
 scene.bloom={p.postBloom,clamp(p.bloomStrength/100,0,1)*(.65f+fx[4]),clamp(p.bloomThreshold/100,0,.95f),std::max(.5f,clamp(p.bloomRadius,1,40)*s/1080.f),std::clamp(p.renderQuality,0,1)};
 scene.linear=p.style==Style::Linear||p.style==Style::Waveform||p.style==Style::Landscape;
 auto line=[&](Vec u,Vec v,float width,Color col,float g=0){scene.objects.push_back({Kind::Line,u,v,0,width,col,g});};
 auto ring=[&](Vec u,float rr,float width,Color col,float g=0){scene.objects.push_back({Kind::Ring,u,{},rr,width,col,g});};
 auto dot=[&](Vec u,float rr,Color col,float g=0){scene.objects.push_back({Kind::Dot,u,{},rr,0,col,g});};
 const float glow=s*.013f*clamp(p.glow/100+fx[4]*.65f),thick=std::max(1.f,std::min(s*.0045f,tau*r/n*.54f));
 const float styledThick=(p.barWidth==100&&p.barGap==46)?thick:barThickness(thick,tau*r/n,p.barWidth,p.barGap);
 const float optics=clamp(p.opticalHalo/100),core=clamp(p.prismaticCore/100),depthAmount=clamp(p.particleDepth/100);
 auto barLine=[&](Vec u,Vec v,float width,Color color){
  scene.objects.push_back({p.barCap==1?Kind::FlatLine:Kind::Line,u,v,0,width,color,glow});
  // Narrow, inset two-tone light core; the original silhouette is retained.
  if(core>0&&width>=1&&std::hypot(v.x-u.x,v.y-u.y)>width*1.2f){
   auto pos=[&](float x){return Vec{u.x+(v.x-u.x)*x,u.y+(v.y-u.y)*x};};
   auto mid=mix(color,p.middle,.65f),tip=mix(color,Color{1,1,1,color.a},.65f);
   mid.a=color.a*core*.82f;tip.a=color.a*core*.95f;
   scene.objects.push_back({Kind::FlatLine,pos(.10f),pos(.62f),0,width*.60f,mid,0});
   scene.objects.push_back({Kind::FlatLine,pos(.62f),pos(.91f),0,width*.60f,tip,0});
  }
 };
 auto frequency=[&](int i){return p.mirror?1-std::abs(2.f*i/n-1):float(i)/n;};
 // Layered spectral light rings, sensitized to bass and energy, no new
 // full-resolution passes. Skip the circular ornament on linear designs.
 if(optics>0&&!scene.linear&&scale>0){
  const float pulse=clamp(.3f+.5f*analysis.signals[1]+.2f*analysis.signals[5]);
  const float rr=r+bar*1.15f,wid=std::max(.75f,s*.0015f);
  ring(c,r*.975f,wid,opacity(p.primary,optics*(.20f+.36f*pulse)),s*.018f*optics);
  ring(c,rr,wid,opacity(p.accent,optics*(.10f+.18f*pulse)),s*.026f*optics);
  // Two short orbiting light arcs with smooth taper at the ends.
  for(int arm=0;arm<2;arm++){
   const float th=phase+t*.30f+arm*pi;
   for(int j=0;j<18;j++){
    const float u=float(j)/18,v=float(j+1)/18,fade=std::sin(pi*(u+v)*.5f);
    auto color=mix(p.primary,p.accent,(u+v)*.5f);
    line(polar(c,th+u*.86f,rr+s*.014f),polar(c,th+v*.86f,rr+s*.014f),wid*(1+fade*.95f),opacity(color,optics*fade*(.55f+.45f*pulse)),s*.007f*optics);
   }
   const Vec tip=polar(c,th+.68f,rr+s*.014f);
   dot(tip,std::max(.85f,s*.0034f),opacity(mix(p.primary,Color{1,1,1,1},.40f),optics*(.48f+.48f*pulse)),s*.012f*optics);
  }
 }
 // Emit effects as draw primitives, backend independent.
 int particleMode=std::clamp(p.particleMode,0,3);
 if(particleMode!=particleModeLast||(particleW&& (particleW!=w||particleH!=h))){particles.clear();carry=0;}
 particleModeLast=particleMode;particleW=w;particleH=h;
 const float lifeScale=clamp(p.particleLife/100,.25f,2.f),sizeScale=clamp(p.particleSize/100,.25f,3.f);
 float emit=dt*fx[2]*85*clamp(p.particleDensity/100,0,3);
 if(particleMode==3)emit=analysis.onset?fx[2]*70*clamp(p.particleDensity/100,0,3):0;
 if(profile&&particleMode==3)emit*=1+.30f*transients[0];
 carry=std::min(particleMode==3?48.f:12.f,carry+emit);
 while(carry>=1&&particles.size()<512){
  carry--;float th=random()*tau,rr=r*(.9f+random()*.2f),speed=s*(.02f+random()*.09f)*clamp(p.particleSpeed/100,.1f,3),life=1.1f+random()*1.4f;
  Vec velocity{std::cos(th)*speed,std::sin(th)*speed};
  if(particleMode==1){velocity={-std::sin(th)*speed,std::cos(th)*speed};}
  else if(particleMode==2){rr*=1.65f;velocity={-velocity.x,-velocity.y};}
  else if(particleMode==3){speed*=2.3f;velocity={std::cos(th)*speed,std::sin(th)*speed};life*=.65f;}
  life*=lifeScale;
  particles.push_back({polar(c,th,rr),velocity,life,life,s*(.0009f+random()*.0028f)*sizeScale,random()<.5f?p.primary:p.accent});
  // Derive a stable depth from the existing RNG state without consuming it.
  uint32_t seed=rng;seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;
  particles.back().depth=float(seed>>8)*(1.f/16777216);
 }
 std::vector<Primitive> foreground;
 if(depthAmount>0)foreground.reserve(particles.size()*3);
 for(auto &v:particles){
  v.life-=dt;
  if(particleMode==1){
   float dx=v.position.x-c.x,dy=v.position.y-c.y,dist=std::max(1.f,std::hypot(dx,dy)),angular=std::hypot(v.velocity.x,v.velocity.y)/dist;
   float angle=angular*dt,cs=std::cos(angle),sn=std::sin(angle);
   Vec next{c.x+dx*cs-dy*sn,c.y+dx*sn+dy*cs};
   v.velocity={-dy*angular,dx*angular};v.position=next;
  }else if(particleMode==2){
   float dx=c.x-v.position.x,dy=c.y-v.position.y,dist=std::hypot(dx,dy);
   if(dist<r*.50f){v.life=0;continue;}
   float speed=std::hypot(v.velocity.x,v.velocity.y);v.velocity={dx/dist*speed,dy/dist*speed};v.position.x+=v.velocity.x*dt;v.position.y+=v.velocity.y*dt;
  }else{v.position.x+=v.velocity.x*dt;v.position.y+=v.velocity.y*dt;}
  float a=clamp(v.life/v.total);float trail=clamp(p.particleTrail/100,0,1);
  if(depthAmount<=0){
   if(trail>.01f)line({v.position.x-v.velocity.x*trail*.18f,v.position.y-v.velocity.y*trail*.18f},v.position,v.size*.9f,opacity(v.color,a*.42f));
   dot(v.position,v.size,opacity(v.color,a),s*.0018f);
  }else{
   // 2.5D dust: stable depth controls projection, opacity, size and near
   // halo. Draw distant dust first, foreground last, without sorting state.
   const float d=v.depth,projection=1+depthAmount*(d-.5f)*.65f;
   Vec pt{c.x+(v.position.x-c.x)*projection,c.y+(v.position.y-c.y)*projection};
   float sz=v.size*(1+depthAmount*(d-.5f)*1.3f),alpha=a*(1-depthAmount*(1-d)*.65f);
   Color tint=mix(v.color,p.middle,depthAmount*(1-d)*.35f);
   auto& target=d<.5f?scene.objects:foreground;
   if(trail>.01f)target.push_back({Kind::Line,{pt.x-v.velocity.x*trail*.18f*projection,pt.y-v.velocity.y*trail*.18f*projection},pt,0,sz*.9f,opacity(tint,alpha*.42f),0});
   if(d>.5f)target.push_back({Kind::Dot,pt,{},sz*1.15f,0,opacity(tint,alpha*depthAmount*.20f),s*.005f*depthAmount});
   target.push_back({Kind::Dot,pt,{},sz,0,opacity(tint,alpha),s*.0018f});
  }
 }if(!foreground.empty())scene.objects.insert(scene.objects.end(),foreground.begin(),foreground.end());std::erase_if(particles,[](auto&v){return v.life<=0;});
 shockDelay-=dt;if(fx[3]>.12f&&shockDelay<=0){waves.push_back({r,1,fx[3]});shockDelay=.3f;}
 for(auto&v:waves){v.radius+=dt*s*.19f;v.life-=dt*.83f;ring(c,v.radius,s*.002f,opacity(p.primary,clamp(v.life*v.amplitude*.75f)));}std::erase_if(waves,[](auto&v){return v.life<=0;});
 if(!scene.linear)for(float rr:{r*.94f,r+bar*.46f,r+bar*.94f})ring(c,rr,std::max(1.f,s*.001f),opacity(p.accent,.13f));
 if(scale<=0){motion.apply(scene,p,seconds,scene.objects.size());return scene;}
 auto col=[&](float angle,float freq=0.5f,float level=0.5f){return designColor(p,angle,freq,level);};
 if(fx[7]>.03f&&!scene.linear){ring({c.x-fx[7]*s*.014f,c.y},r*1.013f,s*.0035f,{1,.2f,.42f,fx[7]*.48f});ring({c.x+fx[7]*s*.014f,c.y},r*1.013f,s*.0035f,{.2f,.85f,1,fx[7]*.48f});}
 const size_t spectrumStart=scene.objects.size();
 switch(p.style){
 case Style::Wave: {Vec prev=polar(c,-pi/2+phase,r+bar*a[0]);for(int i=1;i<=n;i++){float th=tau*i/n-pi/2+phase;Vec pt=polar(c,th,r+bar*a[i%n]);line(prev,pt,styledThick,col(th,frequency(i%n),a[i%n]),glow);prev=pt;}break;}
 case Style::Linear: {float ww=std::min(w*.82f,s*1.45f),left=c.x-ww/2,base=c.y+s*.22f;for(int i=0;i<n;i++){float x=left+i*ww/n,len=std::max(s*.008f,a[i]*s*.20f);barLine({x,base-len},{x,base+len*.45f},(p.barWidth==100&&p.barGap==46)?std::max(1.f,ww/n*.55f):barThickness(ww/n*.55f,ww/n,p.barWidth,p.barGap),p.colorMode==0?mix(p.primary,p.accent,float(i)/n):col(tau*i/n,frequency(i),a[i]));}break;}
 case Style::Waveform:{float ww=std::min(w*.87f,s*1.65f),left=c.x-ww/2,base=c.y+s*.22f;Vec prev{};for(int i=0;i<360;i++){float u=i/359.f,v=demo?std::sin(u*84+t*7)*std::sin(u*15+t*2)*.55f:analysis.wave[(int)(u*(fftSize-1))];Vec pt{left+u*ww,base+v*s*.23f*scale};if(i)line(prev,pt,thick,p.colorMode==0?mix(p.primary,p.accent,u):col(tau*u,u,std::abs(v)),glow);prev=pt;}break;}
 case Style::Landscape:{float ww=std::min(w*.78f,s*1.23f);for(int row=8;row>=0;row--){float persp=1-row*.052f,base=c.y+s*.3f-row*s*.034f;Vec prev{};for(int i=0;i<n;i++){Vec pt{c.x-ww*persp/2+i*ww*persp/(n-1),base-a[(i+row*3)%n]*s*.12f*persp};if(i)line(prev,pt,s*.0018f,opacity(p.colorMode==0?mix(p.primary,p.accent,float(i)/n):col(tau*i/n,frequency((i+row*3)%n),a[(i+row*3)%n]),.35f+.65f*(1-row/9.f)),glow*.25f);prev=pt;}}break;}
 case Style::Orb:{
  // Project a displaced spherical mesh; farther segments are dimmer.
  struct Point3{Vec pos;float depth;};
  float spin=phase+t*.18f,tilt=.48f;
  auto project=[&](float lat,float lon,float mag){float rr=r*(1+mag*.14f),x=rr*std::cos(lat)*std::cos(lon+spin),y=rr*std::sin(lat),z=rr*std::cos(lat)*std::sin(lon+spin);float yy=y*std::cos(tilt)-z*std::sin(tilt),zz=y*std::sin(tilt)+z*std::cos(tilt),d=clamp((zz/std::max(1.f,r)+1.15f)/2.3f),perspective=3.5f/(3.5f-zz/std::max(1.f,r));return Point3{{c.x+x*perspective,c.y+yy*perspective},d};};
  struct Segment{Point3 a,b;float hue;};std::vector<Segment> mesh;
  for(int row=1;row<12;row++){float lat=(row/12.f-.5f)*pi;auto prev=project(lat,0,a[(row*7)%n]);for(int i=1;i<=n;i++){float lon=tau*i/n;auto point=project(lat,lon,a[(i+row*7)%n]);mesh.push_back({prev,point,lon});prev=point;}}
  for(int mer=0;mer<12;mer++){float lon=tau*mer/12;auto prev=project(-pi/2,lon,a[(mer*9)%n]);for(int j=1;j<=32;j++){auto point=project(-pi/2+pi*j/32.f,lon,a[(j*3+mer*9)%n]);mesh.push_back({prev,point,lon});prev=point;}}
  std::stable_sort(mesh.begin(),mesh.end(),[](const Segment& a,const Segment& b){return a.a.depth+a.b.depth<b.a.depth+b.b.depth;});
  for(auto& seg:mesh){float depth=(seg.a.depth+seg.b.depth)*.5f;line(seg.a.pos,seg.b.pos,std::max(1.f,s*.0015f*(.65f+depth*.7f)),opacity(col(seg.hue,depth,depth),.17f+.83f*depth),glow*.24f*depth);}
  break;}
 case Style::Radar:{for(int i=1;i<=4;i++)ring(c,r*i/4,s*.0015f,opacity(p.primary,.38f));line(c,polar(c,t*.7f+phase,r),s*.0015f,p.primary,glow);for(int i=0;i<n;i++){float th=tau*i/n;dot(polar(c,th,r*(.2f+.68f*a[i])),thick*.35f,col(th,frequency(i),a[i]),glow*.25f);}break;}
 default: for(int i=0;i<n;i++){float th=tau*i/n-pi/2+phase,len=std::max(s*(p.enhanced?.008f:.012f),bar*a[i]);Color color=col(th,frequency(i),a[i]);
 if(p.style==Style::Dots||p.style==Style::Particles){int count=p.style==Style::Particles?3:1;for(int j=0;j<count;j++)dot(polar(c,th,r+len+j*s*.012f*(1+a[i])),styledThick*(count==1?.72f:.52f/(1+j*.42f)),color,glow*.4f);}
 else {
  float from=p.style==Style::Double?r-len*.58f:r+s*.008f,to=r+len;
  if(p.barDirection==1){from=std::max(r*.1f,r-len);to=r;}else if(p.barDirection==2){from=std::max(r*.1f,r-len*.65f);to=r+len*.65f;}
  barLine(polar(c,th,from),polar(c,th,to),styledThick,color);
 }}
 }
 motion.apply(scene,p,seconds,spectrumStart);
 return scene;
}
}
