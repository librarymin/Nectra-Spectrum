#include "bloom.hpp"
#include <iostream>
#include <random>
#include <stdexcept>
#include <chrono>
namespace prism::gpu {Layer applyBloomReference(Layer,const Bloom&);Layer referenceLayerOriginal(const Scene&);}
void req(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(){try{
 using namespace prism;using namespace prism::gpu;
 std::mt19937 rng(77);
 for(int j=0;j<40;j++){
  Scene s;s.width=17+rng()%211;s.height=11+rng()%143;
  for(int i=0;i<12;i++){float x=float(int(rng()%(s.width+80))-40),y=float(int(rng()%(s.height+80))-40);s.objects.push_back({Kind(i%4),{x,y},{x+25,y+35},float(rng()%90),1.f+rng()%12,{.4f,.8f,.9f,.4f+float(rng()%6)/10},float(rng()%15)});}
  auto original=referenceLayerOriginal(s),updated=referenceLayer(s);req(updated.rgba==referenceLayer(s,4).rgba,"Parallel raster mismatch");req(original.rgba==updated.rgba,"Annulus optimization changed pixels");
  Bloom b{true,.3f+float(rng()%8)/10,.05f+float(rng()%8)/10,1.f+float(rng()%23)};
  req(applyBloom(updated,b,1).rgba==applyBloom(updated,b,4).rgba,"Parallel bloom mismatch");req(applyBloomReference(original,b).rgba==applyBloom(updated,b).rgba,"Bloom optimization changed pixels");
 }
 std::cout<<"PASS: 40 randomized scenes, exact RGBA equality for annular raster and Bloom\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
