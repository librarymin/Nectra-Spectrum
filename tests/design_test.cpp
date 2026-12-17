#include "prism.hpp"
#include "design.hpp"
#include "timeline.hpp"
#include "packing.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
void req(bool b,const char* m){if(!b)throw std::runtime_error(m);}
bool near(float a,float b,float eps=.001f){return std::abs(a-b)<eps;}
int main(){try{
 using namespace prism;
 Settings p;p.primary={1,0,0,1};p.middle={0,1,0,1};p.accent={0,0,1,1};p.colorMode=2;p.gradientMid=30;
 auto a=designColor(p,0,0,0),b=designColor(p,0,.3f,0),c=designColor(p,0,1,0);req(near(a.r,1)&&near(b.g,1)&&near(c.b,1),"Three gradient stops");
 p.colorMode=1;req(near(designColor(p,0,0,0).g,designColor(p,2*std::numbers::pi_v<float>,0,0).g),"Angular seam");
 req(barThickness(5,10,250,80)<=2.001f&&barThickness(5,10,100,0)==5,"Thickness and spacing");
 auto original=p.sensitivity;req(applyDesignPreset(p,1)&&p.background.r>.8&&p.sensitivity==original,"Pastel palette preserves audio settings");
 req(!applyDesignPreset(p,-1)&&!applyDesignPreset(p,int(designPresets.size())),"Invalid preset");
 Engine e;Settings basic;basic.barCap=1;basic.barDirection=1;basic.graph[1].source=Source::None;auto scene=e.frame(basic,{},1,640,360,true);
 size_t flat=0;for(auto& v:scene.objects)if(v.kind==Kind::FlatLine){flat++;auto r=[&](Vec u){return std::hypot(u.x-scene.center.x,u.y-scene.center.y);};req(r(v.from)<=r(v.to)+.001f,"Inward direction");}
 req(flat==size_t(basic.count),"Bar count and flat caps");
 Timeline tl;tl.layers[0].setBase(Property::X,10);LayeredEngine le;auto moved=le.frame(basic,tl,{},1,640,360,true);auto get=[](const Scene&s){return *std::find_if(s.objects.begin(),s.objects.end(),[](auto&v){return v.kind==Kind::FlatLine;});};
 req(near(get(moved).from.x-get(scene).from.x,64)&&near(get(moved).to.x-get(scene).to.x,64),"Flat line endpoints transform");
 Scene test;test.width=32;test.height=32;test.background={0,0,0,1};test.objects.push_back({Kind::FlatLine,{10,12},{22,12},0,6,{1,1,1,1},0});
 auto i=gpu::pack(test)[0];req(i.kind==3&&gpu::coverage(i,15,12)>.99f&&gpu::coverage(i,8,12)==0,"Flat cap coverage");
 auto layer=gpu::referenceLayer(test);req(layer.rgba[(12*32+15)*4+3]==255&&layer.rgba[(12*32+8)*4+3]==0,"CPU alpha raster");
 auto rgb=rasterize(test);req(rgb[(12*32+15)*3]>240&&rgb[(12*32+8)*3]<10,"CPU RGB flat raster");
 Settings bg;bg.backgroundMode=2;auto s1=e.frame(bg,{},1,640,360,true),s2=e.frame(bg,{},2,640,360,true);req(s1.backgroundCenter.x!=s2.backgroundCenter.x,"Animated gradient motion");
 for(int j=0;j<int(designPresets.size());j++){Settings preset;preset.sensitivity=137;preset.style=Style::Wave;preset.title="Keep title";req(applyDesignPreset(preset,j),"Built-in preset");req(preset.sensitivity==137&&preset.style==Style::Wave&&preset.title=="Keep title","Preset only affects design");preset.style=Style::Bars;e.reset();auto sc=e.frame(preset,{},1,320,180,true);auto pixels=rasterize(sc);req(!pixels.empty()&&!sc.objects.empty(),"Preset renders");}
 std::cout<<"PASS: gradients, palettes, width/gap, flat caps CPU coverage, layer transform and animated background\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
