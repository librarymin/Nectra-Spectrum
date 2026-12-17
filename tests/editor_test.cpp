#include "edit_history.hpp"
#include "waveform.hpp"
#include "beat_sync.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace prism;
void check(bool v,const char* msg){if(!v)throw std::runtime_error(msg);}
int main(){try{
 Timeline t;TimelineHistory h;h.reset(t);
 check(!h.canUndo()&&!h.canRedo(),"initial history");
 auto original=t;check(!h.record(t),"no-op ignored");
 auto id=t.append();h.record(t);auto added=t;
 t.layers[id].setKey(Property::Scale,1,120,Interpolation::Smooth);h.record(t);auto keyed=t;
 check(t.layers[id].moveKey(Property::Scale,1,2),"move");h.record(t);auto moved=t;
 check(h.undo(t)&&t==keyed,"undo move");
 check(h.undo(t)&&t==added,"undo key");
 check(h.redo(t)&&t==keyed,"redo key");
 check(h.redo(t)&&t==moved,"redo move");
 h.undo(t);t.layers[id].setBase(Property::Opacity,70);h.record(t);check(!h.canRedo(),"branch clears redo");
 t.layers[id].setKey(Property::Scale,3,110,Interpolation::Linear);
 h.record(t);auto before=t;check(!t.layers[id].moveKey(Property::Scale,1,3)&&!h.record(t)&&t==before,"collision does not create history entry");
 h.reset(t);for(int i=0;i<50;i++){t.layers[id].name=std::to_string(i);h.record(t);}
 check(h.undoCount()==32,"bounded history");
 int count=0;while(h.undo(t))count++;check(count==32,"undo limit");h.reset(t);check(!h.canUndo()&&!h.canRedo(),"project reset");
 Timeline beats;h.reset(beats);BeatAnalysis a;a.duration=4;a.grid={{1,.8f},{2,1.f},{3,.6f}};
 BeatOptions o{BeatSource::Grid,BeatProfile::Combined,0,4,30,1,70};
 check(generateBeatKeys(beats.layers[0],a,o).status==BeatStatus::Ok&&h.record(beats),"auto keys recorded atomically");
 check(h.undo(beats)&&beats==original,"undo entire auto generation");
 check(h.redo(beats)&&!beats.layers[0].tracks[int(Property::Scale)].empty(),"redo automatic keys");
 WaveformEnvelope wave;
 std::vector<float> pcm(sampleRate*2);
 pcm[120]=.9f;pcm[121]=-.8f;pcm[sampleRate+1]=.7f;pcm[sampleRate+2]=-.6f;
 pcm[330]=std::numeric_limits<float>::quiet_NaN();wave.build(pcm);
 check(wave.size()<=WaveformEnvelope::maxBins,"waveform bound");
 auto bins=wave.slice(0,2,2);
 check(bins.size()==2&&bins[0].max==.9f&&bins[0].min==-.8f&&bins[1].max==.7f&&bins[1].min==-.6f,"full audio extrema");
 auto zoom=wave.slice(.002,.004,16);bool found=false;for(auto b:zoom){check(std::isfinite(b.min)&&std::isfinite(b.max),"finite peaks");found|=b.max==.9f;}check(found,"zoomed peak preserved");
 auto outside=wave.slice(2,4,10);check(outside.size()==10&&outside[0].min==0&&outside[0].max==0,"outside silence");
 check(wave.slice(0,2,2049).empty()&&wave.slice(0,-1,10).empty(),"invalid slice");
 wave.build(std::vector<float>{-2,2});auto clipped=wave.slice(0,2./sampleRate,1);check(clipped.size()==1&&clipped[0].min==-1&&clipped[0].max==1,"clipping");
 wave.clear();check(wave.slice(0,1,10).empty(),"clear");
 std::cout<<"PASS: bounded timeline undo/redo, branch and collision safety, auto-key transaction, waveform extrema, zoom, clipping and reset\n";
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
