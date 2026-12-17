#pragma once
#include "timeline.hpp"
#include <functional>
namespace prism {
struct BeatMarker {double time=0;float strength=0;};
struct BeatAnalysis {
 double bpm=0,confidence=0,duration=0;
 bool cancelled=false;
 std::vector<BeatMarker> onsets,grid;
};
// Offline 10 ms hop analysis. Callback returns false to cancel; fraction 0..1.
BeatAnalysis analyzeBeats(std::span<const float> pcm,const std::function<bool(double)>& progress={});
enum class BeatSource {Onsets,Grid};
enum class BeatProfile {Pulse,Glow,Combined};
struct BeatOptions {
 BeatSource source=BeatSource::Onsets;BeatProfile profile=BeatProfile::Combined;
 double start=0,end=0;int fps=30,every=1;float strength=65;
};
enum class BeatStatus {Ok,Invalid,NoMarkers,Occupied,TooMany};
struct BeatGeneration{BeatStatus status=BeatStatus::Invalid;int pulses=0,keys=0;};
// Atomic: all targeted tracks must be empty; failure leaves layer unchanged.
BeatGeneration generateBeatKeys(Layer&,const BeatAnalysis&,const BeatOptions&);
}
