#include "packing.hpp"
#include "bloom.hpp"
#include <iostream>
#include <stdexcept>
void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
int main(){try{
 using namespace prism::gpu;
 Layer l{3,1,{0,0,0,0,64,32,16,128,255,0,128,255}};
 auto s=straightRgba(l);
 require(s[0]==0&&s[3]==0,"transparent pixel");
 require(s[4]==128&&s[5]==64&&s[6]==32&&s[7]==128,"straight RGB, preserve alpha");
 require(s[8]==255&&s[10]==128&&s[11]==255,"opaque pixel");
 prism::Settings cfg;prism::Engine engine;auto scene=engine.frame(cfg,{},0,320,180,true);
 auto raw=straightRgba(applyBloom(referenceLayer(scene),scene.bloom));
 size_t transparent=0,partial=0,opaque=0;for(size_t i=3;i<raw.size();i+=4){if(!raw[i]){transparent++;require(!raw[i-1]&&!raw[i-2]&&!raw[i-3],"transparent black");}else if(raw[i]<255)partial++;else opaque++;}
 require(transparent>0&&partial>0,"actual spectrum transparency");
 std::cout<<"PASS: straight RGBA alpha; transparent="<<transparent<<", partial="<<partial<<", opaque="<<opaque<<"\n";
 }catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
