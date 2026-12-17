#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
namespace prism {
// A monotonic deadline grid. When rendering is slow, skip expired ticks:
// never queue several preview frames to catch up with the audio.
class PreviewCadence {
    static constexpr std::int64_t nsPerSecond=1000000000;
    std::int64_t origin_=0,period_=16666667;
public:
    void reset(std::int64_t now,int fps){origin_=now;period_=(nsPerSecond+(fps==30?15:30))/(fps==30?30:60);}
    int delayMs(std::int64_t now)const{
        const auto elapsed=std::max<std::int64_t>(0,now-origin_);
        const auto remaining=period_-elapsed%period_;
        return static_cast<int>((remaining+999999)/1000000);
    }
};
// Media backends may expose position updates more slowly than the preview.
// Predict by at most 120 ms, stop predicting when the backend stalls, and
// avoid tiny backwards corrections that would reset stateful effects.
class PreviewMediaClock {
    double observed_=-1,last_=-1;
    std::int64_t anchor_=0;
public:
    void reset(){observed_=-1;last_=-1;anchor_=0;}
    double position(double observed,std::int64_t now,double duration){
        if(!std::isfinite(observed)||!std::isfinite(duration)||duration<0)return 0;
        observed=std::clamp(observed,0.,duration);
        if(observed_<0||observed<observed_||observed-observed_>.35||now<anchor_){observed_=observed;last_=observed;anchor_=now;}
        else if(observed!=observed_){observed_=observed;anchor_=now;}
        const double ahead=std::clamp(double(now-anchor_)*1e-9,0.,.12);
        last_=std::clamp(std::max(last_,observed_+ahead),0.,duration);
        return last_;
    }
};
}
