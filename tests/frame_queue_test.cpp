#include "frame_queue.hpp"
#include <thread>
#include <iostream>
#include <stdexcept>
void req(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(){try{
 std::atomic_bool stop=false;prism::FrameQueue<int> q(2);
 std::jthread producer([&]{for(int i=0;i<1000;i++)if(!q.push(i,stop))break;q.close();});
 int x=-1,n=0;while(q.pop(x,stop)){req(x==n,"FIFO order");n++;}producer.join();req(n==1000&&q.highWater()<=2,"Backpressure and drain");
 prism::FrameQueue<int> full(1);full.push(4,stop);std::atomic_bool rejected=false;std::jthread blocked([&]{rejected=!full.push(5,stop);});full.cancel();blocked.join();req(rejected&&!full.pop(x,stop),"Cancel blocked writer");
 prism::FrameQueue<int> empty(1);std::jthread reader([&]{rejected=!empty.pop(x,stop);});stop=true;reader.join();req(rejected,"External cancellation wakes reader");
 req(prism::frameQueueCapacity(3840ull*2160*4)==2&&prism::frameQueueCapacity(1920ull*1080*4)==3,"Memory bounded queue");
 std::cout<<"PASS: FIFO, bounded backpressure, close/drain, cancellation, memory budget\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
