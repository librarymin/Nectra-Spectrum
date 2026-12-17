#include "analysis_cache.hpp"
namespace prism {
void AnalysisCache::clear(){frames_.clear();lookup_.clear();data_=nullptr;size_=0;transforms_=hits_=0;}
const Analysis& AnalysisCache::get(std::span<const float> pcm,int64_t center){
 if(data_!=pcm.data()||size_!=pcm.size()){clear();data_=pcm.data();size_=pcm.size();}
 if(!capacity_){fft_.analyze(pcm,center,scratch_);++transforms_;return scratch_;}
 if(auto it=lookup_.find(center);it!=lookup_.end()){frames_.splice(frames_.begin(),frames_,it->second);++hits_;return frames_.front().value;}
 if(frames_.size()==capacity_){lookup_.erase(frames_.back().center);frames_.pop_back();}
 frames_.emplace_front();auto& entry=frames_.front();entry.center=center;
 fft_.analyze(pcm,center,entry.value);++transforms_;
 try{lookup_.emplace(center,frames_.begin());}catch(...){frames_.pop_front();throw;}
 return entry.value;
}
}
