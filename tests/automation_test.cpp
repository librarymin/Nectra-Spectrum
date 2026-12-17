#include "timeline.hpp"
#include "motion.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace prism;
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
bool near(float a,float b){return std::abs(a-b)<.001f;}
int main(){try{
 using P=Property;using I=Interpolation;
 Layer l;Settings base;base.primary={1,0,0,.8f};base.accent={0,1,0,1};base.motionZoom=15;
 check(propertyCount==15,"15 properties");
 auto p=layerSettings(base,l,2);
 check(p.primary.r==base.primary.r&&p.motionZoom==15&&p.particleMode==base.particleMode,"default inherits");
 check(l.setKey(P::Hue,0,0,I::EaseIn)&&l.setKey(P::Hue,2,240,I::EaseOut)&&l.setKey(P::Hue,4,360,I::Linear),"Hue keys");
 check(near(l.value(P::Hue,1),60)&&near(l.value(P::Hue,3),330),"Easing");
 p=layerSettings(base,l,1);check(near(p.primary.r,1)&&near(p.primary.g,1)&&near(p.primary.b,0)&&near(p.primary.a,.8),"HSV red to yellow");
 p=layerSettings(base,l,2);check(near(p.primary.b,1)&&near(p.primary.r,0),"red to blue");
 l.setKey(P::MotionPreset,0,-1,I::Linear);l.setKey(P::MotionPreset,2,3,I::EaseIn);
 check(l.tracks[int(P::MotionPreset)][0].interpolation==I::Hold&&l.value(P::MotionPreset,1)==-1,"preset step");
 l.setBase(P::Zoom,40);l.setBase(P::Echo,-90);p=layerSettings(base,l,2);
 check(p.motionZoom==100&&p.echoAmount==0&&p.particleMode==3,"preset then offsets clamp");
 check(base.motionZoom==15&&base.primary.r==1,"base unchanged");
 check(!l.moveKey(P::Hue,2,4)&&!l.moveKey(P::Hue,2,-1)&&l.tracks[int(P::Hue)].size()==3,"reject collision / invalid");
 check(l.moveKey(P::Hue,2,3)&&l.tracks[int(P::Hue)][1].time==3&&l.tracks[int(P::Hue)][1].interpolation==I::EaseOut,"move preserves easing");
 check(l.clearTrack(P::Hue)&&l.value(P::Hue,3)==0,"clear restores base");
 Timeline timeline;timeline.layers[0]=l;auto j=timeline.duplicate(0);
 check(j==1&&timeline.layers[j].value(P::MotionPreset,3)==3,"duplicate automation");
 timeline.normalize();check(timeline.layers[0].tracks[int(P::MotionPreset)].size()==2,"normalize automation");
 Timeline colored;colored.layers[0].setKey(P::Hue,0,0,I::Linear);colored.layers[0].setKey(P::Hue,2,120,I::Linear);
 LayeredEngine engine;auto scene=engine.frame(base,colored,{},2,640,360,true);
 check(near(scene.primary.g,1)&&near(scene.primary.r,0)&&!scene.objects.empty(),"render receives animated colors");
 std::cout<<"PASS: new properties, easing, color, hold preset, offsets, exact move, collision, clear, copy, rendered color\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
