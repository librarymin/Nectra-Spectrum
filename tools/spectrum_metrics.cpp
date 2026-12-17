#include "prism.hpp"
#include <fstream>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <stdexcept>
int main(int argc,char** argv){try{
 if(argc<2||argc>4)throw std::runtime_error("Usage: prism-spectrum-metrics input.f32 [fps] [sensitivity]");
 std::ifstream in(argv[1],std::ios::binary|std::ios::ate);auto size=in.tellg();if(!in||size<=0||size%4||size>700000000)throw std::runtime_error("Invalid PCM");
 std::vector<float> pcm(size_t(size)/4);in.seekg(0);in.read(reinterpret_cast<char*>(pcm.data()),size);if(!in)throw std::runtime_error("Read failed");
 int fps=argc>2?std::stoi(argv[2]):30;float sensitivity=argc>3?std::stof(argv[3]):95;if(fps<1||fps>120||sensitivity<0||sensitivity>220)throw std::runtime_error("Invalid options");
 std::cout<<"mode,fps,sensitivity,frames,mean,p95,near_max_percent,mean_frame_delta,max_peak\n";
 for(bool enhanced:{false,true}){
  prism::Settings p;p.enhanced=enhanced;p.sensitivity=sensitivity;
  // Stress profile when user explicitly maximizes gain.
  if(sensitivity>=200){p.headroom=0;p.graph[0].strength=1;}
  prism::Engine e;std::vector<float> all,prev;double delta=0,sum=0;size_t nDelta=0,nearMax=0;int frames=0;float maxPeak=0;
  for(int i=0;i<int(pcm.size()*double(fps)/prism::sampleRate);i++){
   auto s=e.frame(p,pcm,i/double(fps),320,180);frames++;maxPeak=std::max(maxPeak,s.peak);
   for(size_t j=0;j<s.spectrum.size();j++){auto v=s.spectrum[j];all.push_back(v);sum+=v;nearMax+=v>=.95f;if(prev.size()==s.spectrum.size()){delta+=std::abs(v-prev[j]);nDelta++;}}
   prev=std::move(s.spectrum);
  }
  std::sort(all.begin(),all.end());if(all.empty())throw std::runtime_error("No frames");
  std::cout<<(enhanced?"enhanced":"legacy")<<","<<fps<<","<<sensitivity<<","<<frames<<","<<std::fixed<<std::setprecision(5)<<sum/all.size()<<","<<all[size_t((all.size()-1)*.95)]<<","<<100.*nearMax/all.size()<<","<<(nDelta?delta/nDelta:0)<<","<<maxPeak<<"\n";
 }
}catch(std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
