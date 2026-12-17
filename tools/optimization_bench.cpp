#include "timeline.hpp"
#include "packing.hpp"
#include "bloom.hpp"
#include <chrono>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <algorithm>
#include <cstring>
using namespace prism;
using Clock=std::chrono::steady_clock;
template<class F>double ms(F f){auto begin=Clock::now();f();return std::chrono::duration<double,std::milli>(Clock::now()-begin).count();}
int main(int argc,char** argv){try{
 int frames=argc>1?std::stoi(argv[1]):120,renderFrames=argc>2?std::stoi(argv[2]):8;
 if(frames<10||frames>600||renderFrames<2||renderFrames>60)throw std::invalid_argument("Usage: prism-opt-bench [analysis frames 10..600] [raster frames 2..60]");
 std::vector<float> pcm(size_t(sampleRate)*(frames/60+2));
 for(size_t i=0;i<pcm.size();i++)pcm[i]=float(.35*std::sin(2*std::numbers::pi*80*i/sampleRate)+.3*std::sin(2*std::numbers::pi*220*i/sampleRate)+.2*std::sin(2*std::numbers::pi*880*i/sampleRate));
 Settings p;p.count=180;p.bloomStrength=65;p.particleDensity=175;
 std::cout<<"stage,case,baseline_ms_per_frame,optimized_ms_per_frame,speedup,frames\n";
 auto line=[&](const char* stage,const std::string& name,double baseline,double optimized,int n){std::cout<<stage<<','<<name<<','<<baseline/n<<','<<optimized/n<<','<<baseline/optimized<<','<<n<<'\n';};
 auto median=[](std::vector<double> v){std::sort(v.begin(),v.end());return v[v.size()/2];};
 size_t checksum=0;
 for(int layers:{1,3,6}){
  Timeline t;for(int i=1;i<layers;i++){t.append();t.layers.back().style=0;}
  auto run=[&](bool shared){LayeredEngine e(0,shared);e.frame(p,t,pcm,0,640,360);return ms([&]{for(int i=0;i<frames;i++){auto s=e.frame(p,t,pcm,i/60.,640,360);checksum+=s.objects.size();}});};
  std::vector<double> b,o;for(int j=0;j<3;j++){if(j%2){o.push_back(run(true));b.push_back(run(false));}else{b.push_back(run(false));o.push_back(run(true));}}
  line("analysis+geometry",std::to_string(layers)+" layers",median(b),median(o),frames);
 }
 for(auto [w,h]:{std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160}}){
  Engine e;Scene s;for(int i=0;i<30;i++)s=e.frame(p,pcm,i/60.,w,h);
  auto render=[&](unsigned n){return gpu::applyBloom(gpu::referenceLayer(s,n),s.bloom,n);};
  auto reference=render(1),optimized=render(0);
  if(reference.rgba!=optimized.rgba)throw std::runtime_error("Pixel mismatch");
  auto run=[&](unsigned n){return ms([&]{for(int i=0;i<renderFrames;i++){auto pixels=render(n);checksum+=pixels.rgba[pixels.rgba.size()/2];}});};
  std::vector<double> b,o;for(int j=0;j<3;j++){if(j%2){o.push_back(run(0));b.push_back(run(1));}else{b.push_back(run(1));o.push_back(run(0));}}
  line("CPU raster+bloom",std::to_string(w)+"x"+std::to_string(h),median(b),median(o),renderFrames);
 }
 std::cerr<<"checksum="<<checksum<<" | medians of 3 runs; CPU only, no encoder or GPU\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
