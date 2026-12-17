#include "frame_slots.hpp"
#include <array>
#include <deque>
#include <random>
#include <iostream>
#include <stdexcept>
using namespace prism::gpu;
void req(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(){try{
 for(unsigned depth=1;depth<=3;++depth){
  FrameSlots q(depth);std::array<int,3> ids{-1,-1,-1};std::deque<int> expected;std::mt19937 rand(21+depth);
  int next=0,received=0;
  for(int trial=0;trial<10000;++trial){
   if(q.pending()<depth&&(q.pending()==0||rand()%2==0)){
    auto slot=q.next();req(ids[slot]==-1,"Reused in-flight slot");ids[slot]=next;expected.push_back(next++);q.submitted();
   }else{
    auto slot=q.oldest();req(ids[slot]==expected.front(),"FIFO mismatch");req(ids[slot]==received++,"Missing or duplicate frame");ids[slot]=-1;expected.pop_front();q.collected();
   }
   req(q.pending()==expected.size(),"Pending mismatch");
   if(q.pending()==depth){bool rejected=false;try{q.next();}catch(const std::logic_error&){rejected=true;}req(rejected,"Full queue accepted submission");}
  }
  while(q.pending()){auto slot=q.oldest();req(ids[slot]==received++,"Drain order");ids[slot]=-1;q.collected();}
  req(next==received&&q.next()==0,"Drain must reuse slot zero");
  bool rejected=false;try{q.oldest();}catch(const std::logic_error&){rejected=true;}req(rejected,"Empty queue accepted collect");
 }
 req(frameDepth(1920,1080)==3&&frameDepth(3840,2160)==2&&frameDepth(3840,2160,1)==1&&frameDepth(8192,8192)==1,"Readback budget");
 req(frameDepth(1080,1920)==3&&frameDepth(3841,2160)==1,"Aligned row-pitch budget");
 bool bad=false;try{frameDepth(0,1080);}catch(const std::invalid_argument&){bad=true;}req(bad,"Invalid surface accepted");
 std::cout<<"PASS: 30,000 randomized slot transitions, FIFO, wrap, full/empty, drain and readback budget\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
