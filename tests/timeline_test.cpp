#include "timeline.hpp"
#include "prism.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
namespace {
void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
bool near(float a,float b,float epsilon=.001f){return std::abs(a-b)<epsilon;}
}
int main(){try{
 using namespace prism;Layer l;
 check(l.setKey(Property::Opacity,2,0,Interpolation::Linear),"Insert second key");
 check(l.setKey(Property::Opacity,0,100,Interpolation::Linear),"Sorted insert");
 check(near(l.value(Property::Opacity,1),50),"Linear interpolation");
 check(near(l.value(Property::Opacity,5),0),"Hold after last");
 l.setKey(Property::Opacity,0,80,Interpolation::Hold);check(l.tracks[0].size()==2&&near(l.value(Property::Opacity,1),80),"Replace key and hold");
 l.setKey(Property::Opacity,0,100,Interpolation::Smooth);check(near(l.value(Property::Opacity,.5),84.375f),"Smoothstep interpolation");
 check(l.removeKey(Property::Opacity,1.99)&&l.tracks[0].size()==1,"Remove nearby key");
 check(near(l.value(Property::Opacity,5),100),"Single key holds");
 check(!l.setKey(Property::Opacity,-1,50,Interpolation::Linear),"Reject invalid time");
 check(!l.setKey(Property::Opacity,1,std::numeric_limits<float>::infinity(),Interpolation::Linear),"Reject nonfinite");
 l.setBase(Property::Scale,500);check(near(l.value(Property::Scale,0),220),"Property bounds");
 Timeline timeline;check(timeline.layers.size()==1,"Default one layer");
 check(timeline.append()==1&&timeline.layers[1].id!=timeline.layers[0].id,"Add stable id");
 check(timeline.duplicate(0)==1&&timeline.layers[1].id!=timeline.layers[0].id,"Duplicate id");
 auto copied=timeline.layers[1].id;check(timeline.move(1,1)==2&&timeline.layers[2].id==copied,"Reorder stable id");
 check(timeline.erase(2)==1,"Remove layer and selection");
 timeline.layers[1].id=timeline.layers[0].id;timeline.normalize();check(timeline.layers[1].id!=timeline.layers[0].id,"Normalize duplicate ID");
 for(int i=0;i<10;i++){timeline.append();}check(timeline.layers.size()==maxLayers,"Layer count limit");
 Timeline sample;Settings p;p.postBloom=false;LayeredEngine eng;Engine direct;
 auto directFrame=direct.frame(p,{},0,640,360,true);auto one=eng.frame(p,sample,{},0,640,360,true);check(one.objects.size()==directFrame.objects.size(),"Base layer preserves primitive count");
 check(near(one.objects.front().from.x,directFrame.objects.front().from.x),"Default layer preserves position");
 auto second=sample.append();sample.layers[second].style=int(Style::Bars);sample.layers[second].setBase(Property::X,10);sample.layers[second].setBase(Property::Opacity,50);sample.layers[second].setBase(Property::Scale,100);
 eng.reset();auto combined=eng.frame(p,sample,{},0,640,360,true);check(combined.objects.size()==2*one.objects.size(),"Layer stack emits two scenes");
 check(near(combined.objects[one.objects.size()].from.x,one.objects.front().from.x+64),"Layer translation");
 check(near(combined.objects[one.objects.size()].color.a,one.objects.front().color.a*.5f),"Layer opacity");
 sample.layers[second].start=1;sample.layers[second].end=2;eng.reset();check(eng.frame(p,sample,{},.5,640,360,true).objects.size()==one.objects.size(),"Clip not active before start");
 eng.reset();check(eng.frame(p,sample,{},1.5,640,360,true).objects.size()>one.objects.size(),"Clip active inside range");
 sample.layers[0].enabled=false;sample.layers[second].enabled=false;eng.reset();check(eng.frame(p,sample,{},1.5,640,360,true).objects.empty(),"Hide all layers");
 NodeLayout layout;check(layout.move(3,2,-1)&&layout.nodes[3].x==1&&layout.nodes[3].y==0,"Node position bounds");
 check(!layout.move(20,0,0),"Reject invalid node");
 check(connectRoute(p.graph,3,1)&&p.graph[1].source==Source::Treble,"Connect actual graph");
 check(disconnectRoute(p.graph,1)&&p.graph[1].source==Source::None,"Disconnect actual graph");
 check(!connectRoute(p.graph,6,1),"Reject invalid source");
 std::cout<<"PASS: sorted keyframes, hold/linear/smooth interpolation, validation, layer add/duplicate/order/remove, clip/opacity/transform, routing and node layout\n";return 0;
 }catch(std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
