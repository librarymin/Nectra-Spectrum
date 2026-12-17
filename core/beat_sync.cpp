#include "beat_sync.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>
#include <limits>
namespace prism {
namespace {
constexpr int hop=480;
constexpr double dt=double(hop)/sampleRate;
float percentile(std::vector<float> v,double q){
 if(v.empty())return 0;
 auto i=size_t(std::clamp(q,0.,1.)*(v.size()-1));
 std::nth_element(v.begin(),v.begin()+i,v.end());return v[i];
}
}
BeatAnalysis analyzeBeats(std::span<const float> pcm,const std::function<bool(double)>& progress){
 BeatAnalysis out;out.duration=pcm.size()/double(sampleRate);
 auto report=[&](double p){if(progress&&!progress(p)){out.cancelled=true;return false;}return true;};
 if(!report(0)||pcm.size()<size_t(sampleRate/2))return out;
 const size_t n=(pcm.size()+hop-1)/hop;
 std::vector<float> flux(n);std::array<float,fftSize/2> prev{};
 FFT fft;Analysis a{};
 for(size_t i=0;i<n;i++){
  if(i%128==0&&!report(.80*double(i)/n))return out;
  fft.analyze(pcm,int64_t(i)*hop,a);
  double low=0,mid=0,high=0;int lc=0,mc=0,hc=0;
  for(int b=2;b<fftSize/2&&b*sampleRate/fftSize<=12000;b++){
   float v=std::log1p(std::pow(10.f,std::clamp((a.db[b]+60)/20,-5.f,5.f)));
   float d=std::max(0.f,v-prev[b]);prev[b]=v;
   double hz=double(b)*sampleRate/fftSize;
   if(hz<240){low+=d;lc++;}else if(hz<2200){mid+=d;mc++;}else{high+=d;hc++;}
  }
  if(i)flux[i]=float(.55*low/std::max(1,lc)+.30*mid/std::max(1,mc)+.15*high/std::max(1,hc));
 }
 if(!report(.8))return out;
 float maxFlux=*std::max_element(flux.begin(),flux.end());
 if(maxFlux<.009f){report(1);return out;}
 // Local threshold over ~0.7 seconds and a robust global floor.
 const float floor=std::max(.008f,percentile(flux,.50)*1.15f);
 const float reference=std::max(floor*2,percentile(flux,.96));
 std::vector<float> novelty(n);
 std::vector<double> sums(n+1);
 for(size_t i=0;i<n;i++)sums[i+1]=sums[i]+flux[i];
 for(size_t i=0;i<n;i++){
  size_t lo=i>35?i-35:0,hi=std::min(n,i+36);
  float mean=float((sums[hi]-sums[lo])/(hi-lo));
  novelty[i]=std::max(0.f,flux[i]-std::max(floor,mean*1.35f));
 }
 float maxNovel=*std::max_element(novelty.begin(),novelty.end());
 for(size_t i=1;i+1<n;i++){
  if(novelty[i]<std::max(.006f,maxNovel*.035f)||novelty[i]<novelty[i-1]||novelty[i]<=novelty[i+1])continue;
  double t=i*dt;
  // Parabolic sub-hop peak interpolation, bounded to the audio.
  double den=novelty[i-1]-2*novelty[i]+novelty[i+1];
  if(std::abs(den)>1e-9)t+=dt*std::clamp(.5*(novelty[i-1]-novelty[i+1])/den,-.5,.5);
  BeatMarker m{std::clamp(t,0.,out.duration),std::clamp(novelty[i]/reference,0.f,1.f)};
  if(!out.onsets.empty()&&m.time-out.onsets.back().time<.12){
   if(m.strength>out.onsets.back().strength)out.onsets.back()=m;
  }else out.onsets.push_back(m);
 }
 if(out.onsets.size()<4||out.duration<2){report(1);return out;}
 // Smooth novelty before tempo autocorrelation (tolerates small rhythmic jitter).
 std::vector<double> x(n);
 for(size_t i=0;i<n;i++){
  for(int j=-2;j<=2;j++){auto k=int64_t(i)+j;if(k>=0&&k<int64_t(n))x[i]+=novelty[size_t(k)]*(3-std::abs(j))/9.;}
 }
 double mean=std::accumulate(x.begin(),x.end(),0.)/n;
 // Mean-centered normalized correlation; tempo lag range 60–200 BPM.
 for(auto& v:x)v-=mean;
 std::array<double,202> corr{};
 for(int lag=30;lag<=200;lag++){
  if(lag%10==0&&!report(.80+.14*(lag-30)/170))return out;
  if(size_t(lag)>=n/2)continue;
  double cross=0,aa=0,bb=0;
  for(size_t i=lag;i<n;i++){auto a=x[i],b=x[i-lag];cross+=a*b;aa+=a*a;bb+=b*b;}
  corr[lag]=cross/std::sqrt(std::max(1e-20,aa*bb));
 }
 if(!report(.95))return out;
 int best=0;double score=0;
 for(int lag=30;lag<=100;lag++){
  double c=corr[lag];
  if(lag>30&&c<corr[lag-1])continue;
  if(lag<100&&c<corr[lag+1])continue;
  double s=c+.12*std::max(0.,corr[lag*2])-.0008*lag;
  if(s>score){best=lag;score=s;}
 }
 if(!best||corr[best]<.18){report(1);return out;}
 double lag=best;
 if(best>30&&best<100){double den=corr[best-1]-2*corr[best]+corr[best+1];if(std::abs(den)>1e-9)lag+=std::clamp(.5*(corr[best-1]-corr[best+1])/den,-.5,.5);}
 double period=lag*dt,cs=0,sn=0,total=0;
 for(auto m:out.onsets){double angle=2*std::numbers::pi*m.time/period;cs+=m.strength*std::cos(angle);sn+=m.strength*std::sin(angle);total+=m.strength;}
 double coherence=std::hypot(cs,sn)/std::max(1e-9,total);
 out.confidence=std::clamp(.7*corr[best]+.3*coherence,0.,1.);
 if(out.confidence<.22||coherence<.10){report(1);return out;}
 out.bpm=60/period;
 double phase=std::atan2(sn,cs)*period/(2*std::numbers::pi);if(phase<0)phase+=period;
 // A constant-tempo estimate, not a downbeat detector. Keep only the active onset span.
 size_t j=0;
 for(double t=phase;t<out.duration;t+=period){
  if(t<out.onsets.front().time-period*.5||t>out.onsets.back().time+period*.5)continue;
  while(j+1<out.onsets.size()&&std::abs(out.onsets[j+1].time-t)<std::abs(out.onsets[j].time-t))j++;
  double dist=std::abs(out.onsets[j].time-t);
  out.grid.push_back({t,dist<period*.24?out.onsets[j].strength:.35f});
 }
 if(!report(1)){out.onsets.clear();out.grid.clear();out.bpm=out.confidence=0;}
 return out;
}
BeatGeneration generateBeatKeys(Layer& layer,const BeatAnalysis& analysis,const BeatOptions& o){
 BeatGeneration result;
 if(analysis.cancelled||!std::isfinite(analysis.duration)||!std::isfinite(o.start)||!std::isfinite(o.end)||o.start<0||o.end>analysis.duration+1e-6||o.end<=o.start||o.end>86400||o.fps<1||o.fps>60||o.every<1||o.every>16||!std::isfinite(o.strength)||o.strength<=0||o.strength>100||int(o.source)<0||int(o.source)>1||int(o.profile)<0||int(o.profile)>2)return result;
 std::vector<Property> props;
 if(o.profile!=BeatProfile::Glow)props.push_back(Property::Scale);
 if(o.profile!=BeatProfile::Pulse)props.push_back(Property::Glow);
 for(auto p:props)if(!layer.tracks[int(p)].empty()){result.status=BeatStatus::Occupied;return result;}
 auto& markers=o.source==BeatSource::Grid?analysis.grid:analysis.onsets;
 // Use integer frame ticks to prevent close hits and rounding collisions. Keep baseline outside clip.
 const int first=int(std::ceil(o.start*o.fps-1e-8)),last=int(std::floor(o.end*o.fps+1e-8));
 if(last-first<3){result.status=BeatStatus::NoMarkers;return result;}
 struct Pulse{int time;float strength;};
 std::vector<Pulse> pulses;int ordinal=0;
 int attack=std::max(1,int(std::round(.045*o.fps))),release=std::max(1,int(std::round(.17*o.fps)));
 for(auto m:markers){
  if(!std::isfinite(m.time)||!std::isfinite(m.strength)||m.time<o.start||m.time>o.end)continue;
  if(ordinal++%o.every)continue;
  int frame=int(std::round(m.time*o.fps));
  if(frame-attack<first||frame+release>last)continue;
  if(!pulses.empty()&&frame-attack<=pulses.back().time+release)continue;
  pulses.push_back({frame,std::clamp(m.strength,0.f,1.f)});
  if(pulses.size()*3+2>512){result.status=BeatStatus::TooMany;return result;}
 }
 if(pulses.empty()){result.status=BeatStatus::NoMarkers;return result;}
 Layer candidate=layer;
 for(auto p:props){
  float base=candidate.values[int(p)];auto r=propertyRange(p);
  auto key=[&](int tick,float value,Interpolation mode){return candidate.setKey(p,tick/double(o.fps),value,mode);};
  if(!key(first,base,Interpolation::Hold))return result;
  for(auto beat:pulses){
   float amplitude=(p==Property::Scale?32.f:85.f)*(o.strength/100)*(.45f+.55f*beat.strength);
   float peak=std::clamp(base+amplitude,r.min,r.max);
   if(!key(beat.time-attack,base,Interpolation::EaseOut)||!key(beat.time,peak,Interpolation::EaseOut)||!key(beat.time+release,base,Interpolation::Hold))return result;
  }
  if(!key(last,base,Interpolation::Hold))return result;
  result.keys+=int(candidate.tracks[int(p)].size());
 }
 layer=std::move(candidate);result.status=BeatStatus::Ok;result.pulses=int(pulses.size());return result;
}
}
