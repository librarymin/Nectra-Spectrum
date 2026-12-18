#include "backend.hpp"
#include "bloom.hpp"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
namespace {
void require(bool b,const char* text){if(!b)throw std::runtime_error(text);}
using namespace prism;
Scene fixture(int w=127,int h=95){
 Scene s;s.width=w;s.height=h;s.objects={
  {Kind::Line,{7,8},{105,78},0,5,{1,.2f,0,.8f},5},
  {Kind::Ring,{64,45},{},26,2.5f,{.2f,.4f,1,.9f},3},
  {Kind::Dot,{31.5f,31.5f},{},8,0,{0,1,.2f,1},2},
  {Kind::Dot,{37.5f,31.5f},{},6,0,{1,0,1,.5f},0},
  {Kind::Line,{88,10},{88,10},0,8,{1,1,1,.6f},0},
  {Kind::FlatLine,{12,78},{45,85},0,6,{.3f,.8f,.9f,.85f},2}
 };return s;
}
unsigned pixel(const gpu::Layer& l,int x,int y,int channel){return l.rgba[(static_cast<size_t>(y)*l.width+x)*4+channel];}
void compare(const gpu::Layer& reference,const gpu::Layer& actual){require(reference.width==actual.width&&reference.height==actual.height&&reference.rgba.size()==actual.rgba.size(),"Surface size mismatch");size_t mismatch=0;int maxDiff=0;for(size_t i=0;i<reference.rgba.size();i++){int d=std::abs(int(reference.rgba[i])-int(actual.rgba[i]));maxDiff=std::max(maxDiff,d);if(d>5)mismatch++;}
 std::cout<<"GPU vs CPU alpha layer: max channel delta="<<maxDiff<<", >5 delta="<<mismatch<<"/"<<reference.rgba.size()<<'\n';
 require(mismatch<reference.rgba.size()/100+1,"GPU and CPU reference differ by >5 in at least 1% of bytes");
 for(size_t i=0;i<actual.rgba.size();i+=4){require(actual.rgba[i]<=actual.rgba[i+3]+1,"Not premultiplied R");require(actual.rgba[i+1]<=actual.rgba[i+3]+1,"Not premultiplied G");require(actual.rgba[i+2]<=actual.rgba[i+3]+1,"Not premultiplied B");}}
}
int main(int argc,char**argv){
 try{
  using namespace prism;auto scene=fixture();auto instances=gpu::pack(scene);require(instances.size()==scene.objects.size(),"Packing count");require(instances[0].kind==0&&instances[1].kind==2&&instances[2].kind==1&&instances[5].kind==3,"Primitive IDs");
  require(instances[0].toX==105&&instances[0].width==5,"Vertex input layout");
  require(gpu::coverage(instances[2],31.5f,31.5f)==1,"Dot center");require(gpu::coverage(instances[2],1,1)==0,"Transparent outside");require(gpu::coverage(instances[1],90,45)>.8f,"Ring circumference");
  Scene aa=scene;aa.bloom.quality=1;auto aaLayer=gpu::referenceLayer(aa);require(aaLayer.rgba!=gpu::referenceLayer(scene).rgba,"Subpixel AA changes edge samples");
  for(size_t i=0;i<aaLayer.rgba.size();i+=4)for(int c=0;c<3;c++)require(aaLayer.rgba[i+c]<=aaLayer.rgba[i+3],"Subpixel premultiplied alpha");
  require(gpu::cinematicCoverage(instances[2],31.5f,31.5f)==1.f,"Subpixel opaque center");require(gpu::cinematicCoverage(instances[2],1,1)==0.f,"Subpixel exterior");
  // Borrowed-view copy must respect row padding and reject truncated data.
  gpu::Layer packed;std::vector<unsigned char> padded(3*256,0xa5);
  for(int y=0;y<3;++y)for(int x=0;x<20;++x)padded[y*256+x]=static_cast<unsigned char>(y*20+x);
  gpu::LayerView v{5,3,256,padded};require(v.valid(),"Valid padded view");
  gpu::copyLayer(v,packed);require(packed.rgba.size()==60,"Tightly packed copy");
  for(int i=0;i<60;++i)require(packed.rgba[i]==i,"Padding copied into image");
  require(!gpu::LayerView{5,3,19,padded}.valid(),"Reject short stride");
  require(!gpu::LayerView{5,3,256,{padded.data(),531}}.valid(),"Reject truncated final row");
  require(!gpu::LayerView{5,3,0,padded}.valid(),"Reject zero stride");
  auto ref=gpu::referenceLayer(scene);require(ref.rgba.size()==127*95*4,"CPU layer row size");require(pixel(ref,0,0,3)==0,"Background must be transparent");require(pixel(ref,31,31,3)==255,"Fully opaque dot center");require(pixel(ref,31,31,1)>100,"Green foreground");
  Scene bad;bool rejected=false;try{gpu::pack(bad);}catch(const std::invalid_argument&){rejected=true;}require(rejected,"Reject invalid surface");
  Scene empty;empty.width=39;empty.height=21;auto er=gpu::referenceLayer(empty);require(std::all_of(er.rgba.begin(),er.rgba.end(),[](auto x){return x==0;}),"Empty scene transparent");
  std::cout<<"PASS: instance layout, primitive coverage, opaque/transparent alpha, premultiplied reference layer, surface validation\n";
  if(argc>1){std::string mode=argv[1];require(mode=="--warp"||mode=="--hardware","Usage: prism-gpu-test [--warp|--hardware]");gpu::Renderer r(mode=="--warp");std::cout<<"Adapter: "<<r.adapter()<<'\n';compare(ref,r.render(scene));compare(er,r.render(empty));compare(ref,r.render(scene));
 scene.bloom={true,1,.25f,8};auto bloom=gpu::applyBloom(ref,scene.bloom);compare(bloom,r.render(scene));compare(er,r.render(empty));
 auto high=scene;high.bloom.quality=1;
 auto refHigh=gpu::referenceLayer(high);
 compare(gpu::applyBloom(refHigh,high.bloom),r.render(high));
 high.bloom.enabled=false;compare(refHigh,r.render(high)); // Cinematic AA without Bloom.
 compare(bloom,r.render(scene)); // FP16 -> RGBA8 switch, same dimensions.
 auto timing=r.timings();std::cout<<"GPU last frame wall="<<timing.wallMs<<" ms, GPU timestamp="<<timing.gpuMs<<" ms\n";
 std::cout<<"PASS: D3D12 render, readback row pitch, resize, clear, reuse and Bloom\n";
 // Distinct scenes catch stale upload/readback/query slots, including empty
 // frames, Bloom toggles, padded pitches and FIFO wrap while work is pending.
 std::vector<Scene> scenes;std::vector<gpu::Layer> expected;
 for(int i=0;i<11;i++){auto f=fixture(131,97);if(i%4==3)f.objects.clear();else {f.objects[0].color.r=.1f+.07f*i;f.objects[1].radius=12.f+i;f.objects[2].from.x+=i;}f.bloom={i%2==1,.8f,.15f,5.f+i};expected.push_back(r.render(f));scenes.push_back(std::move(f));}
 r.render(empty); // force shared target recreation before async submissions
 const unsigned cap=r.capacity(131,97);require(cap==3,"Expected 3 frame slots");
 for(unsigned i=0;i<cap;++i)r.submit(scenes[i]);
 require(r.pending()==cap,"In-flight count");
 bool full=false,resize=false,sync=false;
 try{r.submit(scenes[cap]);}catch(const std::logic_error&){full=true;}
 try{r.submit(empty);}catch(const std::logic_error&){resize=true;}
 try{r.render(scenes[0]);}catch(const std::logic_error&){sync=true;}
 require(full&&resize&&sync,"Queue contracts");
 size_t next=cap;gpu::Layer received;const unsigned char* storage=nullptr;
 for(size_t i=0;i<scenes.size();++i){
  r.collectInto(received);require(received.rgba==expected[i].rgba,"Synchronous and asynchronous GPU pixels differ");
  if(i==0)storage=received.rgba.data();else require(received.rgba.data()==storage,"Host readback storage reallocated at fixed size");
  if(next<scenes.size())r.submit(scenes[next++]);
 }
 require(!r.pending(),"GPU queue failed to drain");
 bool emptyRejected=false;try{r.collect();}catch(const std::logic_error&){emptyRejected=true;}
 require(emptyRejected,"Collect from empty GPU queue");
 r.submit(empty);r.collectInto(received);compare(er,received);
 // Mapped readback must match the copied path byte-for-byte, including a
 // non-aligned width, slot wrap, and per-frame Bloom changes.
 next=0;
 for(size_t i=0;i<scenes.size();++i){
  while(next<scenes.size()&&r.pending()<r.capacity(131,97))r.submit(scenes[next++]);
  bool called=false;
  r.collectMapped([&](gpu::LayerView pixels){
   require(!called&&pixels.valid()&&pixels.stride%256==0,"Mapped view contract");
   gpu::copyLayer(pixels,received);called=true;
  });
  require(called&&received.rgba==expected[i].rgba,"Mapped readback differs");
 }
 require(!r.pending(),"Mapped queue drain");
 std::cout<<"PASS: 11 distinct frames, exact sync/async GPU pixels, FIFO wrap, Bloom transitions, queue limits and resize\n";
 }
#ifndef _WIN32
  else{bool unavailable=false;try{gpu::Renderer r;}catch(const std::runtime_error&){unavailable=true;}require(unavailable,"Non-Windows backend must reject D3D12");std::cout<<"PASS: non-Windows CPU fallback contract\n";}
#endif
  return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
