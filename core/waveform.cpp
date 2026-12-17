#include "waveform.hpp"
#include "prism.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace prism {
void WaveformEnvelope::build(std::span<const float> pcm){
 clear();count_=pcm.size();if(!count_)return;
 stride_=1+(count_-1)/maxBins;bins_.reserve(1+(count_-1)/stride_);
 for(size_t start=0;start<count_;start+=stride_){
  float lo=1,hi=-1;
  for(size_t i=start;i<std::min(count_,start+stride_);i++){
   float x=std::isfinite(pcm[i])?std::clamp(pcm[i],-1.f,1.f):0;
   lo=std::min(lo,x);hi=std::max(hi,x);
  }
  bins_.push_back({lo,hi});
 }
}
std::vector<WaveRange> WaveformEnvelope::slice(double start,double end,int columns)const{
 if(columns<1||columns>2048||!std::isfinite(start)||!std::isfinite(end)||end<=start||!count_)return {};
 std::vector<WaveRange> out(size_t(columns),WaveRange{});
 double duration=count_/double(sampleRate),step=(end-start)/columns;
 if(!std::isfinite(step))return {};
 for(int i=0;i<columns;i++){
  double a=start+i*step,b=start+(i+1)*step;
  if(b<=0||a>=duration)continue;
  size_t first=std::min(count_-1,size_t(std::floor(std::clamp(a,0.,duration)*sampleRate)));
  size_t last=std::min(count_-1,size_t(std::max(0.,std::ceil(std::clamp(b,0.,duration)*sampleRate)-1)));
  float lo=1,hi=-1;
  for(size_t j=first/stride_;j<=last/stride_&&j<bins_.size();j++){lo=std::min(lo,bins_[j].min);hi=std::max(hi,bins_[j].max);}
  out[i]=lo<=hi?WaveRange{lo,hi}:WaveRange{};
 }
 return out;
}
}
