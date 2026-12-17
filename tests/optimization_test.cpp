#include "timeline.hpp"
#include "packing.hpp"
#include "bloom.hpp"
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <numbers>
#include <limits>
using namespace prism;
void check(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
int main(){try{
 std::vector<float> pcm(sampleRate*2);
 for(size_t i=0;i<pcm.size();i++)pcm[i]=float(.4*std::sin(2*std::numbers::pi*90*i/sampleRate)+.2*std::sin(2*std::numbers::pi*1200*i/sampleRate));
 AnalysisCache cache(3);FFT fft;Analysis expected;
 fft.analyze(pcm,700,expected);auto& a=cache.get(pcm,700);check(a.db==expected.db&&a.wave==expected.wave,"cache FFT match");
 cache.get(pcm,700);check(cache.stats().hits==1&&cache.stats().transforms==1,"cache hit");
 cache.get(pcm,701);cache.get(pcm,702);cache.get(pcm,703);check(cache.stats().entries==3,"cache bounds");
 cache.get(pcm,700);check(cache.stats().transforms==5,"LRU eviction");
 cache.clear();pcm[700]=1;fft.analyze(pcm,700,expected);check(cache.get(pcm,700).wave==expected.wave&&cache.stats().transforms==1,"clear on audio mutation");
 std::vector<float> other(pcm.size());check(cache.get(other,700).wave[fftSize/2]==0&&cache.stats().entries==1,"source identity");
 Timeline timeline;
 for(int i=0;i<5;i++)timeline.append();
 for(int i=0;i<6;i++){auto& l=timeline.layers[i];l.style=i;l.setBase(Property::Scale,85+i*5);l.setBase(Property::Hue,i*20);l.setBase(Property::MotionPreset,i%5);l.setBase(Property::X,i-2);}
 Settings p;LayeredEngine independent(0,false),shared(64);
 auto match=[&](double t){
  auto x=independent.frame(p,timeline,pcm,t,640,360),y=shared.frame(p,timeline,pcm,t,640,360);
  auto gx=gpu::pack(x),gy=gpu::pack(y);
  check(gx.size()==gy.size()&&(gx.empty()||std::memcmp(gx.data(),gy.data(),gx.size()*sizeof(gpu::Instance))==0),"primitive equality");
  check(x.spectrum==y.spectrum&&x.signals==y.signals&&x.bpm==y.bpm&&x.peak==y.peak&&x.gainDb==y.gainDb&&x.bloom.strength==y.bloom.strength,"scene equality");
 };
 for(int i=0;i<45;i++)match(i/30.);
 check(shared.analysisStats().transforms==45,"six layers share a transform");
 independent.reset();shared.reset();for(int i=0;i<45;i++)match(i/30.);
 check(shared.analysisStats().transforms==45&&shared.analysisStats().hits==45,"repeated preview cache");
 timeline.layers[3].enabled=false;timeline.layers[2].setBase(Property::Opacity,0);match(1.6);
 for(auto& l:timeline.layers)l.enabled=false;match(1.7);
 auto stats=shared.analysisStats();check(stats.entries<=64,"bounded preview cache");
 AnalysisCache longCache(512);
 for(int i=0;i<256;i++)longCache.get(pcm,i*400);
 check(longCache.stats().entries==64&&longCache.stats().transforms==256,"cache hard cap");
 auto invalid=[&](auto f){try{f();return false;}catch(const std::invalid_argument&){return true;}};
 check(invalid([&]{shared.frame(p,timeline,pcm,0,0,360);}),"invalid dimensions");
 check(invalid([&]{shared.frame(p,timeline,pcm,std::numeric_limits<double>::infinity(),640,360);}),"invalid time");
 check(invalid([&]{Scene bad;bad.width=-1;bad.height=100;rasterize(bad);}),"invalid raster size");
 // Real geometry including annular primitives and odd sized image.
 Engine e;auto s=e.frame(p,pcm,.6,853,481);
 auto serial=gpu::referenceLayer(s,1),parallel=gpu::referenceLayer(s,6);
 check(serial.rgba==parallel.rgba,"parallel raster preserves bytes");
 check(gpu::applyBloom(serial,s.bloom,1).rgba==gpu::applyBloom(parallel,s.bloom,6).rgba,"parallel bloom preserves bytes");
 // Odd dimensions and overlapping all-shape randomized coverage are tested separately.
 std::cout<<"PASS: raw FFT LRU, identity/invalidation, six layer exact geometry, cache replay, hidden layers, parallel raster/Bloom bytes\n";
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
