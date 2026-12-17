#include "prism.hpp"
#include "backend.hpp"
#include "bloom.hpp"
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <numbers>
#include <algorithm>
int main(int argc,char**argv){
 try{
  using namespace prism;using Clock=std::chrono::steady_clock;
  const std::string mode=argc>1?argv[1]:"--cpu";
  int w=argc>2?std::stoi(argv[2]):1280,h=argc>3?std::stoi(argv[3]):720,n=argc>4?std::stoi(argv[4]):20;
  if((mode!="--cpu"&&mode!="--hardware"&&mode!="--warp")||w<64||h<64||w>3840||h>2160||n<1||n>120)throw std::invalid_argument("Usage: prism-render-bench [--cpu|--hardware|--warp] [width height frames]");
  Settings p;p.count=180;p.radius=26;p.sensitivity=115;p.graph[0]={Source::Full,.9f};p.particleDensity=175;p.bloomStrength=65;Engine e;std::vector<float> pcm(48000*2);
  for(size_t i=0;i<pcm.size();i++){double t=i/48000.;pcm[i]=float(.35*std::sin(2*std::numbers::pi*80*t)+.3*std::sin(2*std::numbers::pi*220*t)+.2*std::sin(2*std::numbers::pi*880*t)+.08*std::sin(2*std::numbers::pi*5000*t));}
  Scene s;for(int i=0;i<45;i++)s=e.frame(p,pcm,i/30.,w,h);
  auto cpu=[&]{return gpu::applyBloom(gpu::referenceLayer(s),s.bloom);};
  auto first=cpu();if(first.rgba.empty())throw std::runtime_error("Empty CPU layer");
  double cpuMs=0;unsigned checksum=0;
  for(int i=0;i<n;i++){auto t=Clock::now();auto result=cpu();cpuMs+=std::chrono::duration<double,std::milli>(Clock::now()-t).count();for(size_t j=0;j<result.rgba.size();j+=257)checksum+=result.rgba[j];}
  cpuMs/=n;std::cout<<"Surface: "<<w<<'x'<<h<<" | "<<s.objects.size()<<" primitives | "<<n<<" timed frames\n";
  std::cout<<"CPU reference + Bloom: "<<cpuMs<<" ms/frame ("<<1000/cpuMs<<" fps), checksum="<<checksum<<"\n";
  if(mode!="--cpu"){gpu::Renderer renderer(mode=="--warp");for(int i=0;i<3;i++)renderer.render(s);
   double wall=0,gpuTime=0;int validTimes=0;unsigned check=0;
   for(int i=0;i<n;i++){auto result=renderer.render(s);if(result.rgba.size()!=first.rgba.size())throw std::runtime_error("GPU layer size mismatch");auto ts=renderer.timings();wall+=ts.wallMs;if(ts.gpuMs>=0){gpuTime+=ts.gpuMs;validTimes++;}for(size_t j=0;j<result.rgba.size();j+=257)check+=result.rgba[j];}
   wall/=n;std::cout<<"Adapter: "<<renderer.adapter()<<"\nGPU render+upload/readback wall: "<<wall<<" ms/frame ("<<1000/wall<<" fps), checksum="<<check<<"\n";
   if(validTimes)std::cout<<"GPU command-list timestamp (draw/post/copy): "<<gpuTime/validTimes<<" ms/frame\n";else std::cout<<"GPU timestamps unavailable\n";
   std::cout<<"CPU/GPU wall ratio (layer only): "<<cpuMs/wall<<"x\n";
   const unsigned cap=renderer.capacity(w,h);
   auto expected=renderer.render(s);
   // Warm every slot, then compare batch throughput with synchronous calls.
   for(unsigned i=0;i<cap;i++)renderer.submit(s);
   for(unsigned i=0;i<cap;i++)renderer.collect();
   auto run=[&](bool async){
    double elapsed=0;unsigned received=0;
    for(int i=0;i<n;){
     const unsigned batch=std::min<unsigned>(async?cap:1,n-i);
     std::vector<gpu::Layer> results;results.reserve(batch);
     auto begin=Clock::now();
     for(unsigned j=0;j<batch;++j)renderer.submit(s);
     for(unsigned j=0;j<batch;++j)results.push_back(renderer.collect());
     elapsed+=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
     for(const auto& result:results){if(result.rgba!=expected.rgba)throw std::runtime_error("Sync/async pixel mismatch");++received;}
     i+=batch;
    }
    if(received!=unsigned(n)||renderer.pending())throw std::runtime_error("Frame count mismatch");
    return elapsed/n;
   };
   const double syncMs=run(false),asyncMs=run(true);
   std::cout<<"Sync vs async batch ("<<cap<<" slots): "<<syncMs<<" -> "<<asyncMs<<" ms/frame; "<<syncMs/asyncMs<<"x; exact RGBA equality\n";
  }
  std::cout<<"This benchmark excludes DSP, Qt composition, video encoding and disk I/O. No performance claims without hardware measurements.\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
