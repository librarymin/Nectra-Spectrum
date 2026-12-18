#pragma once
#include <cmath>
#include <limits>
#include <algorithm>
namespace prism::exporting {
// Half-open interval [start,end): each frame starts at start+i/fps.
// Snap numerical noise at exactly integral boundaries, not actual short clips.
inline int frameCount(double start,double end,int fps){
 if(!std::isfinite(start)||!std::isfinite(end)||start<0||end<=start||(fps!=30&&fps!=60))return 0;
 const double n=(end-start)*fps;
 if(!std::isfinite(n)||n>std::numeric_limits<int>::max())return 0;
 const double nearest=std::round(n);
 return static_cast<int>(std::max(1.,std::abs(n-nearest)<=1e-8?nearest:std::ceil(n)));
}
}
