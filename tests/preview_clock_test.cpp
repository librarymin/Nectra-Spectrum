#include "preview_clock.hpp"
#include <cmath>
#include <iostream>
#include <cstdlib>
static void require(bool v,const char* msg){if(!v){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){
 prism::PreviewCadence c;
 for(int rate:{30,60}){
  c.reset(0,rate);std::int64_t now=0;int frames=0;
  while(now<10000000000LL){now+=c.delayMs(now)*1000000LL;if(now<=10000000000LL)++frames;now+=2000000;}
  require(std::abs(frames-rate*10)<=1,"deadline cadence must not drift");
 }
 c.reset(0,60);require(c.delayMs(55000000)>0&&c.delayMs(55000000)<=17,"late render skips expired slots");
 prism::PreviewMediaClock m;
 require(m.position(1,0,10)==1,"initial");
 require(std::abs(m.position(1,16666667,10)-1.016666667)<1e-6,"subframe interpolation");
 require(std::abs(m.position(1,500000000,10)-1.12)<1e-6,"stall cap");
 require(m.position(1.1,510000000,10)>=1.12,"no tiny reverse");
 require(m.position(1.2,520000000,10)>=1.2,"position update");
 require(m.position(.5,530000000,10)==.5,"backward seek resets");
 m.reset();require(m.position(8,540000000,10)==8,"explicit reset");
 require(m.position(9.99,600000000,10)==9.99,"jump reset");
 require(m.position(9.99,620000000,10)==10,"end clamp");
 std::cout<<"PASS preview cadence 30/60 and bounded media clock\n";
}
