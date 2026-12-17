#pragma once
#include "prism.hpp"
#include <list>
#include <algorithm>
#include <unordered_map>
namespace prism {
struct AnalysisCacheStats {uint64_t transforms=0,hits=0;size_t entries=0;};
// Optional cross-frame LRU for a stable, immutable PCM buffer. Returned reference
// remains valid only until the next get/clear. No stateful envelope data cached.
class AnalysisCache {
 struct Entry {int64_t center;Analysis value;};
 FFT fft_;
 std::list<Entry> frames_;
 std::unordered_map<int64_t,std::list<Entry>::iterator> lookup_;
 const float* data_=nullptr;size_t size_=0,capacity_=0;
 uint64_t transforms_=0,hits_=0;
 Analysis scratch_;
public:
 explicit AnalysisCache(size_t capacity=0):capacity_(std::min<size_t>(capacity,64)){}
 AnalysisCache(const AnalysisCache&)=delete;
 AnalysisCache& operator=(const AnalysisCache&)=delete;
 const Analysis& get(std::span<const float>,int64_t center);
 // Must be called on source replacement or mutation, including address reuse.
 void clear();
 AnalysisCacheStats stats()const{return {transforms_,hits_,frames_.size()};}
};
}
