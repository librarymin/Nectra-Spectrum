#pragma once
#include <algorithm>
#include <cstddef>
#include <stdexcept>
namespace prism::gpu {
// Single-owner FIFO of GPU submission slots. A slot cannot be reused until
// its fence has completed AND its readback has been collected by the caller.
class FrameSlots {
 unsigned limit_,head_=0,count_=0;
public:
 explicit FrameSlots(unsigned limit=1):limit_(std::clamp(limit,1u,3u)){}
 unsigned capacity()const{return limit_;}
 unsigned pending()const{return count_;}
 unsigned next()const{if(count_==limit_)throw std::logic_error("GPU frame queue full");return (head_+count_)%limit_;}
 void submitted(){(void)next();++count_;}
 unsigned oldest()const{if(!count_)throw std::logic_error("GPU frame queue empty");return head_;}
 void collected(){(void)oldest();head_=(head_+1)%limit_;if(--count_==0)head_=0;}
};
// D3D12 RGBA8 readback row pitch (256-byte aligned). Budget is the readback
// pool alone, not shared render targets, upload buffers or Qt/FFmpeg images.
inline unsigned frameDepth(int w,int h,unsigned limit=3){
 if(w<=0||h<=0||w>8192||h>8192)throw std::invalid_argument("Invalid GPU surface dimensions");
 const auto pitch=(static_cast<std::size_t>(w)*4+255)&~std::size_t(255);
 const auto bytes=pitch*static_cast<std::size_t>(h);
 return static_cast<unsigned>(std::clamp<std::size_t>((64ull*1024*1024)/bytes,1,std::clamp(limit,1u,3u)));
}
}
