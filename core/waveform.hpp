#pragma once
#include <span>
#include <vector>
#include <cstddef>
namespace prism {
struct WaveRange {float min=0,max=0;};
// Bounded peak envelope for timeline display (mono PCM 48 kHz).
class WaveformEnvelope {
 size_t count_=0,stride_=1;
 std::vector<WaveRange> bins_;
public:
 static constexpr size_t maxBins=8192;
 void build(std::span<const float>);
 void clear(){count_=0;stride_=1;bins_.clear();}
 size_t size()const{return bins_.size();}
 std::vector<WaveRange> slice(double startSeconds,double endSeconds,int columns)const;
};
}
