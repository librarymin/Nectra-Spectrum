#pragma once
#include <span>
#include <vector>
namespace prism {
struct DynamicsConfig {
 float sensitivity=95,headroom=18,attackMs=35,releaseMs=180,noiseFloor=-80,tilt=2;
 bool autoGain=true;
 int responseProfile=0; float transientAmount=50;
};
struct DynamicsResult {
 std::vector<float> levels;
 float gainDb=0;
};
// Coherent-gain calibration for the existing Blackman-window FFT.
// Input bins are the old magnitude/FFT-length dB values.
float bandDb(std::span<const float> db,float hz,float ratio,float hzPerBin);
float envelope(float previous,float target,float dt,float attackMs,float releaseMs);
float boundedPeak(float value);
// Frequency-dependent time constants for optional response presets.
struct ReactionShape {float attack=1,release=1;};
ReactionShape reactionShape(float hz,int profile);
class TransientEnvelope {
 float fast_=0,slow_=0;
public:
 float update(float target,float dt);
};
class SpectrumDynamics {
 std::vector<float> levels_;
 float gain_=0;
 std::vector<TransientEnvelope> transients_;
 int profile_=0; bool mirror_=true;
public:
 void reset();
 DynamicsResult update(std::span<const float> db,int n,bool mirror,float dt,const DynamicsConfig&,float rmsDb);
};
}
