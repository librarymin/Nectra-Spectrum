#include "bloom.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
namespace {
void require(bool b,const char* m){if(!b)throw std::runtime_error(m);}
unsigned px(const prism::gpu::Layer& l,int x,int y,int c){return l.rgba[(static_cast<size_t>(y)*l.width+x)*4+c];}
}
int main(){try{
 using namespace prism;Scene scene;scene.width=33;scene.height=31;scene.objects={{Kind::Dot,{16.5f,15.5f},{},4,0,{1,1,1,1},0}};
 auto base=gpu::referenceLayer(scene);auto off=gpu::applyBloom(base,{false,1,.25f,8});require(base.rgba==off.rgba,"Bloom disabled must be no-op");
 auto zero=gpu::applyBloom(base,{true,0,.25f,8});require(base.rgba==zero.rgba,"Zero gain must be no-op");
 auto bloom=gpu::applyBloom(base,{true,1,.25f,8});require(bloom.rgba.size()==base.rgba.size(),"Odd dimensions");
 require(px(base,22,15,3)==0&&px(bloom,22,15,3)>0,"Horizontal halo should extend");
 require(px(base,16,21,3)==0&&px(bloom,16,21,3)>0,"Vertical halo should extend");
 require(px(bloom,16,15,3)==255&&px(bloom,16,15,0)==255,"Opaque core retained");
 for(size_t i=0;i<bloom.rgba.size();i+=4)for(int c=0;c<3;c++)require(bloom.rgba[i+c]<=bloom.rgba[i+3],"Premultiplied alpha invariant");
 scene.objects[0].color={.1f,.1f,.1f,1};auto dim=gpu::referenceLayer(scene);require(gpu::applyBloom(dim,{true,1,.9f,8}).rgba==dim.rgba,"Threshold should reject dim source");
 Scene empty;empty.width=1;empty.height=3;auto blank=gpu::referenceLayer(empty);require(gpu::applyBloom(blank,{true,1,.2f,8}).rgba==blank.rgba,"Empty/one pixel dimension invariant");
 // Cinematic float intermediate: broader low-energy halo, no-op contracts,
 // ordered quantization invariant and deterministic row workers.
 auto high=gpu::applyBloom(base,{true,1,.25f,8,1});
 require(high.rgba!=bloom.rgba,"Cinematic halo differs from classic");
 require(px(high,16,15,3)==255&&px(high,16,15,0)==255,"Cinematic opaque core retained");
 require(gpu::applyBloom(base,{false,1,.25f,8,1}).rgba==base.rgba,"Cinematic disabled no-op");
 require(gpu::applyBloom(base,{true,0,.25f,8,1}).rgba==base.rgba,"Cinematic zero no-op");
 require(gpu::applyBloom(dim,{true,1,.9f,8,1}).rgba==dim.rgba,"Cinematic threshold rejects dim pixels");
 require(gpu::applyBloom(blank,{true,1,.2f,8,1}).rgba==blank.rgba,"Cinematic empty surface");
 require(gpu::applyBloom(base,{true,1,.25f,8,1},1).rgba==gpu::applyBloom(base,{true,1,.25f,8,1},4).rgba,"Cinematic deterministic across threads");
 for(size_t i=0;i<high.rgba.size();i+=4)for(int c=0;c<3;c++)require(high.rgba[i+c]<=high.rgba[i+3],"Cinematic alpha invariant");
 unsigned farClassic=0,farHigh=0;
 for(int y=0;y<scene.height;y++)for(int x=0;x<scene.width;x++)if((x-16)*(x-16)+(y-15)*(y-15)>100){farClassic+=px(bloom,x,y,3);farHigh+=px(high,x,y,3);}
 require(farHigh>farClassic,"Wide kernel extends farther than classic");
 Engine engine;Settings cfg;cfg.style=Style::Orb;for(int i=0;i<8;i++){auto frame=engine.frame(cfg,{},i/30.,640,360,true);require(frame.bloom.enabled&&frame.objects.size()>500,"Orb and Bloom scene");}
 cfg.renderQuality=1;require(engine.frame(cfg,{},1,64,64,true).bloom.quality==1,"Quality propagated to scene");
 std::cout<<"PASS: cinematic float Bloom, ordered dither,  bloom off/zero, horizontal+vertical halo, threshold, odd dimensions, premultiplied alpha, empty surface, perspective orb\n";
 return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
