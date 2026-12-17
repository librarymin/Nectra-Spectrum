#pragma once
#include "prism.hpp"
#include "analysis_cache.hpp"
#include <memory>
#include <unordered_map>
namespace prism {
enum class Property {Opacity,Scale,X,Y,Rotation,Sensitivity,Radius,Glow,Hue,MotionPreset,Zoom,Shake,Spin,Echo,Glitch,Count};
enum class Interpolation {Hold,Linear,Smooth,EaseIn,EaseOut};
constexpr int propertyCount=static_cast<int>(Property::Count);
struct Range {float min,max,initial;};
Range propertyRange(Property);
struct Keyframe {double time=0;float value=0;Interpolation interpolation=Interpolation::Linear;bool operator==(const Keyframe&)const=default;};
using Track=std::vector<Keyframe>;
struct Layer {
 uint32_t id=1;
 std::string name="Spectrum 1";
 bool enabled=true;
 int style=-1; // -1 inherits project style
 double start=0,end=-1;
 std::array<float,propertyCount> values{};
 std::array<Track,propertyCount> tracks;
 Layer();
 bool operator==(const Layer&)const=default;
 bool active(double time)const;
 float value(Property,double time)const;
 void setBase(Property,float);
 bool setKey(Property,double,float,Interpolation);
 bool moveKey(Property,double from,double to);
 bool clearTrack(Property);
 bool removeKey(Property,double,double tolerance=.035);
};
Settings layerSettings(const Settings&,const Layer&,double time);
constexpr size_t maxLayers=6;
struct Timeline {
 std::vector<Layer> layers;
 uint32_t nextId=2;
 Timeline();
 bool operator==(const Timeline&)const=default;
 int append();
 int duplicate(size_t i);
 int erase(size_t i);
 int move(size_t i,int delta);
 void normalize();
};
class LayeredEngine {
 std::unordered_map<uint32_t,std::unique_ptr<Engine>> engines;
 Engine idle;
 AnalysisCache cache;
 bool shared_;
 Engine& engine(uint32_t id);
public:
 explicit LayeredEngine(size_t cacheFrames=0,bool shared=true):cache(cacheFrames),shared_(shared){}
 void reset(); // resets motion only; cache requires explicit source invalidation
 void clearAudioCache(){cache.clear();}
 AnalysisCacheStats analysisStats()const{return cache.stats();}
 Scene frame(const Settings&,const Timeline&,std::span<const float> pcm,double seconds,int w,int h,bool demo=false);
};
// Persisted node locations; graph topology stays constrained to the existing
// 6 source outputs and 8 effect inputs, with one source per effect.
struct NodePosition {float x=0,y=0;};
struct NodeLayout {
 std::array<NodePosition,14> nodes;
 NodeLayout();
 bool move(int index,float x,float y);
};
bool connectRoute(Graph&,int source,int effect);
bool disconnectRoute(Graph&,int effect);
}
