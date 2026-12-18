#include "export_pipeline.hpp"
#include <iostream>
#include <stdexcept>
void req(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(){try{
 using namespace prism;using namespace prism::exporting;
 Scene scene;Settings p;scene.width=3840;scene.height=2160;scene.backgroundMode=0;scene.center={1920,1080};
 auto k=backgroundKey(scene,p,false,0);
 scene.objects.push_back({Kind::Dot,{1,2},{},3});req(k==backgroundKey(scene,p,false,0),"Reactive geometry does not invalidate static background");
 scene.center.x++;req(!(k==backgroundKey(scene,p,false,0)),"Gradient position invalidates");
 scene.center.x--;scene.accent.r+=.1f;req(!(k==backgroundKey(scene,p,false,0)),"Hue invalidates");
 auto image=backgroundKey(scene,p,true,42);scene.center.x++;scene.accent.b+=.1f;
 req(image==backgroundKey(scene,p,true,42),"Image background independent of spectrum motion");
 req(!(image==backgroundKey(scene,p,true,43)),"New image invalidates");
 p.dim++;req(!(image==backgroundKey(scene,p,true,42)),"Dim invalidates");
 scene.backgroundMode=2;auto animated=backgroundKey(scene,p,false,0);scene.backgroundCenter.x++;
 req(!(animated==backgroundKey(scene,p,false,0)),"Animated position invalidates");
 req(writeAllowance(100,0)==100&&writeAllowance(pipeChunk*4,0)==pipeChunk,"Bounded chunk");
 req(writeAllowance(pipeChunk*4,pipeWindow-20)==20&&writeAllowance(100,pipeWindow)==0,"Bounded pending bytes");
 // Exercise short writes and partial drains over a complete 4K RGBA frame.
 std::size_t remaining=3840ull*2160*4,pending=0,accepted=0,drained=0,maximum=0;
 while(remaining||pending){
  const auto allowance=writeAllowance(remaining,pending);
  if(allowance){const auto written=std::max<std::size_t>(1,allowance/2);remaining-=written;pending+=written;accepted+=written;maximum=std::max(maximum,pending);}
  if(pending){auto n=std::min(pending,std::size_t(197123));pending-=n;drained+=n;}
 }
 req(accepted==3840ull*2160*4&&drained==accepted&&maximum<=pipeWindow,"No dropped bytes and bounded memory");
 std::cout<<"PASS: background cache invalidation, pipe chunk bound and short-write flow\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
