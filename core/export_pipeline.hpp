#pragma once
#include "prism.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
namespace prism::exporting {
// All values affecting the cached base image; motion, gradient and hue
// changes invalidate it. Image content identity is provided by the caller.
struct BackgroundKey {
 int width=0,height=0,mode=0;
 std::uint64_t image=0;
 bool hasImage=false;
 std::array<float,16> values{};
 bool operator==(const BackgroundKey&)const=default;
};
inline BackgroundKey backgroundKey(const Scene& s,const Settings& p,bool hasImage,std::uint64_t image){
 BackgroundKey k;
 k.width=s.width;k.height=s.height;k.hasImage=hasImage;k.image=hasImage?image:0;k.mode=hasImage?1:s.backgroundMode;
 const auto put=[&](std::size_t i,Color c){k.values[i]=c.r;k.values[i+1]=c.g;k.values[i+2]=c.b;k.values[i+3]=c.a;};
 put(0,s.background);
 if(hasImage)k.values[4]=p.dim;
 else if(s.backgroundMode==0){put(4,s.primary);put(8,s.accent);k.values[12]=s.center.x;k.values[13]=s.center.y;}
 else if(s.backgroundMode==2){put(8,s.accent);k.values[12]=s.backgroundCenter.x;k.values[13]=s.backgroundCenter.y;k.values[14]=s.backgroundGlow;}
 return k;
}
// Bounded application-side pipe write window. At most 8 MiB of pending
// raw RGBA data; larger writes amortize QProcess copy/wakeup overhead.
inline constexpr std::size_t pipeChunk=4u*1024u*1024u;
inline constexpr std::size_t pipeWindow=8u*1024u*1024u;
inline std::size_t writeAllowance(std::size_t remaining,std::size_t pending){
 return pending>=pipeWindow?0:std::min({remaining,pipeWindow-pending,pipeChunk});
}
}
