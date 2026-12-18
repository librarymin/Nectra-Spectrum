#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <memory>
#include <string>
#include <vector>
#include "dynamics.hpp"
namespace prism {
constexpr int fftSize=4096, sampleRate=48000;
enum class Source { None=-1, Sub, Bass, Mid, Treble, Full, Beat };
enum class Effect { Spectrum, Pulse, Particles, Shockwave, Bloom, Rotation, Zoom, Chroma };
enum class Style { Bars, Wave, Dots, Double, Linear, Waveform, Orb, Landscape, Radar, Particles };
struct Color { float r=0,g=0,b=0,a=1; };
struct Route { Source source=Source::None; float strength=0; };
using Graph=std::array<Route,8>;
struct Settings {
 Style style=Style::Bars; int count=144; float radius=24,sensitivity=95,headroom=18,barLength=90,smooth=70,glow=38,dim=45;
 bool mirror=true,showText=true,postBloom=true,enhanced=true,autoGain=true;
 float attackMs=35,releaseMs=180,noiseFloor=-80,spectralTilt=2;
 int responseProfile=0;float transientAmount=50;
 float bloomStrength=55,bloomThreshold=28,bloomRadius=14,particleDensity=100,particleSpeed=100,particleTrail=30;
 int colorMode=0,barCap=0,barDirection=0,backgroundMode=0;
 int renderQuality=0; // 0 legacy, 1 cinematic (subpixel AA + float bloom)
 int particleMode=0; // 0 legacy outward, 1 orbit, 2 inward, 3 beat burst
 float particleLife=100,particleSize=100;
 float opticalHalo=0,prismaticCore=0,particleDepth=0,echoTint=0;
 float motionZoom=0,motionShake=0,motionSpin=0,echoAmount=0,echoMs=500,glitchAmount=0;
 float gradientMid=50,gradientAngle=0,barWidth=100,barGap=46,backgroundIntensity=18,backgroundSpeed=55;
 Color middle{.46f,.80f,.92f,1};
 Color primary{.522f,.969f,.855f,1},accent{.463f,.584f,1,1},background{.031f,.059f,.114f,1};
 std::string title="AFTERGLOW",artist="PRISM SPECTRUM"; Graph graph{};
 Settings();
};
struct Analysis { std::array<float,6> signals{}; std::array<float,fftSize/2> db{}; std::array<float,fftSize> wave{}; bool onset=false; float bpm=0; };
float softPeak(float value);
float routeValue(const Route&,const Analysis&);
class FFT {
 std::array<double,fftSize> re{},im{},window{}; std::array<int,fftSize> rev{};
 std::array<double,fftSize/2> cos{},sin{};
 public: FFT(); void analyze(std::span<const float> samples,std::int64_t center,Analysis& out);
};
struct Vec { float x=0,y=0; };
enum class Kind { Line, Dot, Ring, FlatLine };
inline bool isLine(Kind k){return k==Kind::Line||k==Kind::FlatLine;}
struct Primitive { Kind kind; Vec from,to; float radius=0,width=1; Color color; float glow=0; };
struct Bloom { bool enabled=false; float strength=0,threshold=.28f,radius=7; int quality=0; };
struct Scene {
 int width=0,height=0; Color background,accent,primary; Vec center; float innerRadius=0; bool linear=false;
 Bloom bloom;
 int backgroundMode=0;Vec backgroundCenter;float backgroundGlow=0;
 float peak=0,bpm=0,gainDb=0; std::vector<float> spectrum; std::array<float,6> signals{}; std::vector<Primitive> objects; std::array<float,3> transients{};
};
// Bounded, time-sampled geometry history. No previous full-resolution frame
// buffers are allocated, and all backends receive identical primitives.
class MotionState {
 struct Sample {double t;std::vector<Primitive> geometry;};
 std::vector<Sample> history;
 double last=-1;
 int width=0,height=0;
public:
 void reset();
 void apply(Scene&,const Settings&,double seconds,size_t spectrumStart);
};
class Engine {
 std::unique_ptr<FFT> fft; Analysis analysis; std::vector<float> levels; SpectrumDynamics dynamics;bool lastEnhanced=true;
 int lastResponseProfile=0;std::array<TransientEnvelope,3> reactiveFlux{};
 float previousTime=-1,average=0,previousEnergy=0,lastBeat=-100,beat=0,phase=0,shockDelay=0;
 std::vector<float> intervals;
 struct Particle{Vec position,velocity;float life,total,size;Color color;float depth=.5f;};
 struct Wave{float radius,life,amplitude;};
 std::vector<Particle> particles; std::vector<Wave> waves; float carry=0;
 MotionState motion;int particleModeLast=0,particleW=0,particleH=0;
 uint32_t rng=1; float random();
 public:
 void reset(); Scene frameAnalyzed(const Settings&,const Analysis&,double seconds,int w,int h,bool demo=false);
 Scene frame(const Settings&,std::span<const float> pcm,double seconds,int w,int h,bool demo=false);
};
std::vector<uint8_t> rasterize(const Scene&);
}
