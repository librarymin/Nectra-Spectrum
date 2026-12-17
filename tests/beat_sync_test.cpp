#include "beat_sync.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <numbers>
using namespace prism;
void check(bool ok,const char* m){if(!ok)throw std::runtime_error(m);}
std::vector<float> clicks(double bpm,float amplitude=1){
 double interval=60/bpm;
 std::vector<float> x(sampleRate*12);
 for(double t=.35;t<11.5;t+=interval){
  size_t start=size_t(t*sampleRate);
  for(int i=0;i<2400&&start+i<x.size();i++){double s=double(i)/sampleRate;x[start+i]=amplitude*float(std::exp(-s*110)*(.7*std::sin(2*std::numbers::pi*95*s)+.3*std::sin(2*std::numbers::pi*1900*s)));}
 }
 return x;
}
int main(){try{
 auto silence=analyzeBeats(std::vector<float>(sampleRate*4));
 check(silence.onsets.empty()&&silence.bpm==0&&silence.grid.empty(),"silence");
 auto a=analyzeBeats(clicks(120));
 std::cout<<"120: "<<a.bpm<<" confidence "<<a.confidence<<" onsets "<<a.onsets.size()<<" grid "<<a.grid.size()<<"\n";
 check(std::abs(a.bpm-120)<3&&a.confidence>.45&&a.onsets.size()>=20&&a.grid.size()>=20,"120 BPM click track");
 for(auto m:a.onsets){double nearest=.35+std::round((m.time-.35)/.5)*.5;check(std::abs(m.time-nearest)<.055,"onset accuracy");}
 for(auto m:a.grid){double nearest=.35+std::round((m.time-.35)/.5)*.5;check(std::abs(m.time-nearest)<.065,"grid accuracy");}
 auto b=analyzeBeats(clicks(90,.3f));
 std::cout<<"90: "<<b.bpm<<" confidence "<<b.confidence<<" onsets "<<b.onsets.size()<<" grid "<<b.grid.size()<<"\n";
 check(std::abs(b.bpm-90)<3&&b.onsets.size()>=15,"90 BPM quieter");
 auto c=analyzeBeats(clicks(160,.5f));std::cout<<"160: "<<c.bpm<<" confidence "<<c.confidence<<"\n";
 check(std::abs(c.bpm-160)<4,"160 BPM");
 auto cancelled=analyzeBeats(clicks(120),[](double p){return p<.04;});check(cancelled.cancelled,"cancel");
 Layer l;BeatOptions o{BeatSource::Grid,BeatProfile::Combined,0,12,30,1,75};
 auto r=generateBeatKeys(l,a,o);check(r.status==BeatStatus::Ok&&r.pulses>=20&&r.keys>100,"generate keys");
 auto& track=l.tracks[int(Property::Scale)];
 for(auto k:track)check(std::abs(k.time*30-std::round(k.time*30))<1e-5,"frame aligned");
 check(l.value(Property::Scale,0)==100&&l.value(Property::Scale,12)==100&&l.value(Property::Scale,20)==100,"baseline outside");
 check(l.value(Property::Scale,track[2].time)>100,"pulse");
 auto before=track.size();check(generateBeatKeys(l,a,o).status==BeatStatus::Occupied&&track.size()==before,"no overwrite");
 Layer manual;manual.setKey(Property::Glow,1,50,Interpolation::Linear);
 check(generateBeatKeys(manual,a,o).status==BeatStatus::Occupied&&manual.tracks[int(Property::Scale)].empty(),"atomic collision");
 BeatAnalysis longTrack;longTrack.duration=400;for(int i=1;i<800;i++)longTrack.grid.push_back({i*.5,1});
 Layer longLayer;o.end=400;check(generateBeatKeys(longLayer,longTrack,o).status==BeatStatus::TooMany&&longLayer.tracks[int(Property::Scale)].empty(),"limit atomic");
 o.every=8;check(generateBeatKeys(longLayer,longTrack,o).status==BeatStatus::Ok,"thinning");
 Layer invalid;o.end=401;check(generateBeatKeys(invalid,longTrack,o).status==BeatStatus::Invalid,"range");
 Layer off;Settings settings;Timeline timeline;timeline.layers[0]=l;LayeredEngine eng;
 auto scene=eng.frame(settings,timeline,{},track[2].time,480,270,true);check(!scene.objects.empty(),"render generated tracks");
 std::cout<<"PASS: silence, tempo, onset/grid timing, cancellation, frame snap, baseline, conflict and capacity safety, rendering\n";
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
