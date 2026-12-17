#include "timeline.hpp"
#include "motion.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <numbers>
#include <unordered_set>
namespace prism {
namespace {
int idx(Property p){return static_cast<int>(p);}
float sane(float x,float fallback){return std::isfinite(x)?x:fallback;}
float limit(Property p,float v){auto r=propertyRange(p);float x=std::clamp(sane(v,r.initial),r.min,r.max);return p==Property::MotionPreset?std::round(x):x;}
}
Range propertyRange(Property p){
 switch(p){
 case Property::Opacity:return {0,100,100};
 case Property::Scale:return {25,220,100};
 case Property::X:case Property::Y:return {-100,100,0};
 case Property::Rotation:return {-360,360,0};
 case Property::Sensitivity:return {0,220,100};
 case Property::Radius:return {25,150,100};
 case Property::Glow:return {0,200,100};
 case Property::Hue:return {-360,360,0};
 case Property::MotionPreset:return {-1,4,-1};
 case Property::Zoom:case Property::Shake:case Property::Echo:case Property::Glitch:return {-100,100,0};
 case Property::Spin:return {-200,200,0};
 default:return {0,1,0};
 }
}
Layer::Layer(){for(int i=0;i<propertyCount;i++)values[i]=propertyRange(static_cast<Property>(i)).initial;}
bool Layer::active(double t)const{return enabled&&std::isfinite(t)&&t>=start&&(end<0||t<end);}
void Layer::setBase(Property p,float v){int i=idx(p);if(i>=0&&i<propertyCount)values[i]=limit(p,v);}
float Layer::value(Property p,double t)const{
 int i=idx(p);if(i<0||i>=propertyCount)return 0;const auto& track=tracks[i];
 if(track.empty()||!std::isfinite(t))return limit(p,values[i]);
 auto next=std::upper_bound(track.begin(),track.end(),t,[](double t,const Keyframe& k){return t<k.time;});
 if(next==track.begin())return limit(p,next->value);
 auto prev=std::prev(next);if(next==track.end()||prev->interpolation==Interpolation::Hold)return limit(p,prev->value);
 double u=std::clamp((t-prev->time)/std::max(1e-9,next->time-prev->time),0.,1.);
 if(prev->interpolation==Interpolation::Smooth)u=u*u*(3-2*u);
 else if(prev->interpolation==Interpolation::EaseIn)u=u*u;
 else if(prev->interpolation==Interpolation::EaseOut)u=1-(1-u)*(1-u);
 return limit(p,float(prev->value+(next->value-prev->value)*u));
}
bool Layer::setKey(Property p,double time,float v,Interpolation mode){
 int i=idx(p);if(i<0||i>=propertyCount||!std::isfinite(time)||time<0||time>86400||!std::isfinite(v))return false;
 if(static_cast<int>(mode)<0||static_cast<int>(mode)>4)mode=Interpolation::Linear;
 if(p==Property::MotionPreset)mode=Interpolation::Hold;
 auto& track=tracks[i];auto it=std::lower_bound(track.begin(),track.end(),time,[](const Keyframe& k,double t){return k.time<t;});
 if(it!=track.end()&&std::abs(it->time-time)<1e-6){it->value=limit(p,v);it->interpolation=mode;return true;}
 if(it!=track.begin()){auto prior=std::prev(it);if(std::abs(prior->time-time)<1e-6){prior->value=limit(p,v);prior->interpolation=mode;return true;}}
 if(track.size()>=512)return false;
 track.insert(it,{time,limit(p,v),mode});return true;
}
bool Layer::removeKey(Property p,double t,double tolerance){
 int i=idx(p);if(i<0||i>=propertyCount||!std::isfinite(t)||tolerance<0)return false;auto& track=tracks[i];auto nearest=track.end();double best=tolerance;
 for(auto it=track.begin();it!=track.end();++it){double d=std::abs(it->time-t);if(d<=best){best=d;nearest=it;}}
 if(nearest==track.end())return false;
 track.erase(nearest);return true;
}
bool Layer::moveKey(Property p,double from,double to){
 int i=idx(p);if(i<0||i>=propertyCount||!std::isfinite(from)||!std::isfinite(to)||to<0||to>86400)return false;
 auto& track=tracks[i];auto it=std::find_if(track.begin(),track.end(),[&](const Keyframe& k){return std::abs(k.time-from)<1e-6;});
 if(it==track.end())return false;
 if(std::abs(it->time-to)<1e-6)return true;
 if(std::any_of(track.begin(),track.end(),[&](const Keyframe& k){return std::abs(k.time-to)<1e-6;}))return false;
 auto k=*it;track.erase(it);return setKey(p,to,k.value,k.interpolation);
}
bool Layer::clearTrack(Property p){int i=idx(p);if(i<0||i>=propertyCount)return false;tracks[i].clear();return true;}
// HSV hue rotation preserves the chosen color's saturation, value and alpha.
static Color hueShift(Color c,float degrees){
 if(std::fmod(degrees,360.f)==0)return c;
 float hi=std::max({c.r,c.g,c.b}),lo=std::min({c.r,c.g,c.b}),d=hi-lo;
 if(d<=1e-7f)return c;
 float h=hi==c.r?(c.g-c.b)/d:hi==c.g?2+(c.b-c.r)/d:4+(c.r-c.g)/d;
 h=std::fmod(h+degrees/60,6.f);if(h<0)h+=6;
 float x=d*(1-std::abs(std::fmod(h,2.f)-1)),r=0,g=0,b=0;
 switch(int(h)){case 0:r=d;g=x;break;case 1:r=x;g=d;break;case 2:g=d;b=x;break;case 3:g=x;b=d;break;case 4:r=x;b=d;break;default:r=d;b=x;}
 return {r+lo,g+lo,b+lo,c.a};
}
Settings layerSettings(const Settings& base,const Layer& l,double t){
 Settings p=base;
 if(l.style>=0&&l.style<10)p.style=static_cast<Style>(l.style);
 p.sensitivity=std::clamp(base.sensitivity*l.value(Property::Sensitivity,t)/100,0.f,220.f);
 p.radius=std::clamp(base.radius*l.value(Property::Radius,t)/100,15.f,38.f);
 p.glow=std::clamp(base.glow*l.value(Property::Glow,t)/100,0.f,100.f);
 float hue=l.value(Property::Hue,t);
 p.primary=hueShift(p.primary,hue);p.accent=hueShift(p.accent,hue);p.middle=hueShift(p.middle,hue);
 int preset=int(l.value(Property::MotionPreset,t));if(preset>=0)applyMotionPreset(p,preset);
 p.motionZoom=std::clamp(p.motionZoom+l.value(Property::Zoom,t),0.f,100.f);
 p.motionShake=std::clamp(p.motionShake+l.value(Property::Shake,t),0.f,100.f);
 p.motionSpin=std::clamp(p.motionSpin+l.value(Property::Spin,t),-100.f,100.f);
 p.echoAmount=std::clamp(p.echoAmount+l.value(Property::Echo,t),0.f,100.f);
 p.glitchAmount=std::clamp(p.glitchAmount+l.value(Property::Glitch,t),0.f,100.f);
 return p;
}
Timeline::Timeline(){layers.emplace_back();}
int Timeline::append(){if(layers.size()>=maxLayers)return -1;Layer layer;layer.id=nextId++;layer.name="Spectrum "+std::to_string(layer.id);layer.style=static_cast<int>(Style::Dots);layer.values[idx(Property::Opacity)]=65;layer.values[idx(Property::Scale)]=115;layers.push_back(std::move(layer));return static_cast<int>(layers.size()-1);}
int Timeline::duplicate(size_t i){if(i>=layers.size()||layers.size()>=maxLayers)return -1;Layer copy=layers[i];copy.id=nextId++;copy.name+=" copy";layers.insert(layers.begin()+i+1,std::move(copy));return static_cast<int>(i+1);}
int Timeline::erase(size_t i){if(i>=layers.size()||layers.size()<2)return -1;layers.erase(layers.begin()+i);return static_cast<int>(std::min(i,layers.size()-1));}
int Timeline::move(size_t i,int delta){if(i>=layers.size())return -1;int j=int(i)+delta;if(j<0||j>=int(layers.size()))return int(i);auto layer=std::move(layers[i]);layers.erase(layers.begin()+i);layers.insert(layers.begin()+j,std::move(layer));return j;}
void Timeline::normalize(){
 if(layers.empty())layers.emplace_back();
 if(layers.size()>maxLayers)layers.resize(maxLayers);
 uint32_t endId=2;std::unordered_set<uint32_t> ids;
 for(auto& l:layers){if(l.id==0||l.id>1000000000u||ids.contains(l.id)){while(ids.contains(endId))++endId;l.id=endId++;}ids.insert(l.id);endId=std::max(endId,l.id+1);l.start=std::clamp(std::isfinite(l.start)?l.start:0.,0.,86400.);l.end=std::isfinite(l.end)?l.end:-1;if(l.end>=0)l.end=std::clamp(l.end,l.start,86400.);else l.end=-1;l.style=std::clamp(l.style,-1,9);for(int i=0;i<propertyCount;i++){auto p=static_cast<Property>(i);l.setBase(p,l.values[i]);auto old=std::move(l.tracks[i]);l.tracks[i].clear();for(auto k:old)l.setKey(p,k.time,k.value,k.interpolation);}}
 nextId=endId;
}
Engine& LayeredEngine::engine(uint32_t id){auto& ptr=engines[id];if(!ptr)ptr=std::make_unique<Engine>();return *ptr;}
void LayeredEngine::reset(){engines.clear();idle.reset();}
Scene LayeredEngine::frame(const Settings& base,const Timeline& timeline,std::span<const float> pcm,double t,int w,int h,bool demo){
 // Keep only live runtime state; a stable layer ID preserves motion through edits/order changes.
 std::erase_if(engines,[&](const auto& kv){return std::none_of(timeline.layers.begin(),timeline.layers.end(),[&](const Layer& l){return l.id==kv.first;});});
 if(w<1||h<1||w>8192||h>8192)throw std::invalid_argument("Invalid dimensions");
 if(!std::isfinite(t)||std::abs(t)>86400)throw std::invalid_argument("Invalid frame time");
 const Analysis* shared=shared_?&cache.get(pcm,static_cast<int64_t>(t*sampleRate)):nullptr;
 Scene result{};bool first=true;
 for(const auto& l:timeline.layers){if(!l.active(t)||l.value(Property::Opacity,t)<=0)continue;
  Settings p=layerSettings(base,l,t);
  auto& e=engine(l.id);auto frame=shared?e.frameAnalyzed(p,*shared,t,w,h,demo):e.frame(p,pcm,t,w,h,demo);
  const float alpha=l.value(Property::Opacity,t)/100,scale=l.value(Property::Scale,t)/100,angle=l.value(Property::Rotation,t)*std::numbers::pi_v<float>/180,cs=std::cos(angle),sn=std::sin(angle);
  const Vec origin=frame.center,center{origin.x+w*l.value(Property::X,t)/100,origin.y+h*l.value(Property::Y,t)/100};
  auto transform=[&](Vec v){float x=(v.x-origin.x)*scale,y=(v.y-origin.y)*scale;return Vec{center.x+x*cs-y*sn,center.y+x*sn+y*cs};};
  for(auto& v:frame.objects){v.from=transform(v.from);if(isLine(v.kind))v.to=transform(v.to);v.radius*=scale;v.width*=scale;v.glow*=scale;v.color.a*=alpha;}
  if(first){result=std::move(frame);first=false;}
  else{result.peak=std::max(result.peak,frame.peak);result.bloom.strength=std::max(result.bloom.strength,frame.bloom.strength);result.objects.insert(result.objects.end(),frame.objects.begin(),frame.objects.end());}
 }
 if(first){result=shared?idle.frameAnalyzed(base,*shared,t,w,h,demo):idle.frame(base,pcm,t,w,h,demo);result.objects.clear();result.peak=0;result.spectrum.clear();result.gainDb=0;}
 return result;
}
NodeLayout::NodeLayout(){for(int i=0;i<6;i++)nodes[i]={.05f,float(i)/5};for(int i=0;i<8;i++)nodes[i+6]={.78f,float(i)/7};}
bool NodeLayout::move(int index,float x,float y){if(index<0||index>=int(nodes.size())||!std::isfinite(x)||!std::isfinite(y))return false;nodes[index]={std::clamp(x,0.f,1.f),std::clamp(y,0.f,1.f)};return true;}
bool connectRoute(Graph& graph,int source,int effect){if(source<0||source>=6||effect<0||effect>=8)return false;graph[effect].source=static_cast<Source>(source);return true;}
bool disconnectRoute(Graph& graph,int effect){if(effect<0||effect>=8)return false;graph[effect].source=Source::None;return true;}
}
