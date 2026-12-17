#include "dynamics.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace prism {
namespace {
float safe(float x,float fallback){return std::isfinite(x)?x:fallback;}
float bound(float x,float lo,float hi){return std::clamp(safe(x,lo),lo,hi);}
float power(float db){return std::pow(10.f,bound(db,-120,20)/10);}
}
float bandDb(std::span<const float> db,float hz,float ratio,float hzPerBin){
 if(db.size()<3||hzPerBin<=0||!std::isfinite(hz)||!std::isfinite(ratio)||ratio<=0)return -120;
 const float k=bound(hz/hzPerBin,1,float(db.size()-1));
 float left=std::max(1.f,k/ratio),right=std::min(float(db.size()-1),k*ratio);
 float result;
 if(right-left<1){
  int lo=int(k),hi=std::min(int(db.size())-1,lo+1);float a=k-lo;
  result=power(db[lo])*(1-a)+power(db[hi])*a;
 }else{
  float sum=0,weight=0,peak=0;
  for(int i=std::max(1,int(std::floor(left-.5f)));i<=std::min(int(db.size())-1,int(std::ceil(right+.5f)));i++){
   float overlap=std::max(0.f,std::min(right,i+.5f)-std::max(left,i-.5f));
   if(overlap<=0)continue;
   float v=power(db[i]);sum+=overlap*v;weight+=overlap;peak=std::max(peak,v);
  }
  result=weight>0?.6f*sum/weight+.4f*peak:power(db[int(k)]);
 }
 // 20*log10(2 / Blackman coherent gain 0.42).
 return std::clamp(10*std::log10(std::max(1e-12f,result))+13.5556f,-120.f,12.f);
}
float envelope(float previous,float target,float dt,float attackMs,float releaseMs){
 previous=safe(previous,0);target=safe(target,0);dt=bound(dt,0,1);
 float tau=bound(target>previous?attackMs:releaseMs,1,5000)/1000;
 return previous+(target-previous)*(-std::expm1(-dt/tau));
}
float boundedPeak(float x){
 x=std::max(0.f,safe(x,0));
 // Rational soft knee: retains separation even far above nominal gain.
 return x<=.58f?x:.58f+.415f*(x-.58f)/(x-.58f+.65f);
}
void SpectrumDynamics::reset(){levels_.clear();gain_=0;}
DynamicsResult SpectrumDynamics::update(std::span<const float> db,int n,bool mirror,float dt,const DynamicsConfig& p,float rmsDb){
 n=std::clamp(n,1,240);if(levels_.size()!=static_cast<size_t>(n)){levels_.assign(n,0);gain_=0;}
 const float floor=bound(p.noiseFloor,-100,-45),tilt=bound(p.tilt,0,6),sens=std::sqrt(bound(p.sensitivity/95,0,3));
 float logSpan=std::log(15000.f/38),ratio=std::exp(logSpan/(mirror?float(n):float(n)*2));
 std::vector<float> bands(n),active;active.reserve(n);
 float peak=-120;
 for(int i=0;i<n;i++){
  float q=mirror?1-std::abs(2.f*i/n-1):float(i)/n,hz=38*std::exp(logSpan*q);
  float raw=bandDb(db,hz,ratio,48000.f/4096);
  // Never raise below-floor bins with tilt or AGC. Smooth gate across a 6 dB knee.
  float gate=bound((raw-floor)/6,0,1);
  bands[i]=gate>0?raw+tilt*std::log2(hz/1000.f)*gate:-120;
  peak=std::max(peak,bands[i]);
 }
 for(float x:bands)if(x>floor+6&&x>=peak-36)active.push_back(x);
 float desired=0;
 if(p.autoGain&&rmsDb>-55&&active.size()>=4){
  auto it=active.begin()+static_cast<size_t>((active.size()-1)*.90f);
  std::nth_element(active.begin(),it,active.end());
  desired=bound(-14-*it,-18,12);
 }
 if(p.autoGain)gain_=envelope(gain_,desired,dt,1600,220);else gain_=0;
 // Positive headroom raises the ceiling rather than shrinking the noise gate.
 float ceiling=-10+bound(p.headroom,0,30)*.5f;
 for(int i=0;i<n;i++){
  float visualFloor=std::min(floor+12.f,ceiling-18.f);
  float x=bands[i]<=floor?0:std::max(0.f,(bands[i]+gain_-visualFloor)/(ceiling-visualFloor));
  x=std::pow(std::min(x,3.f),2.3f)*sens;
  // Silence is never automatically amplified. Preserve dynamic decays.
  if(rmsDb<=-85)x=0;
  levels_[i]=envelope(levels_[i],x,dt,p.attackMs,p.releaseMs);
 }
 return {levels_,gain_};
}
}
