#pragma once
#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>
#include <system_error>
namespace prism {
// All jobs write disjoint row ranges. Keep draw order within each range.
// Small surfaces run serially; bounded workers avoid unbounded oversubscription.
inline unsigned rowWorkers(int width,int height,unsigned requested=0){
 if(width<=0||height<=0)return 1;
 auto hw=std::max(1u,std::thread::hardware_concurrency());
 unsigned n=requested?requested:std::min(6u,hw);
 n=std::clamp(n,1u,6u);
 if(!requested&&static_cast<size_t>(width)*height<350000)return 1;
 return std::min(n,static_cast<unsigned>(std::max(1,height/16)));
}
template<class Function>void parallelRows(int width,int height,unsigned requested,Function work){
 unsigned n=rowWorkers(width,height,requested);
 if(n==1){work(0,height);return;}
 const int grain=std::max(16,height/int(n*3));
 std::atomic<int> next{0};
 auto run=[&]{for(;;){int start=next.fetch_add(grain,std::memory_order_relaxed);if(start>=height)break;work(start,std::min(height,start+grain));}};
 // jthreads join even if creating another worker fails. Work callbacks must not throw.
 std::vector<std::jthread> threads;threads.reserve(n-1);
 try{for(unsigned i=1;i<n;i++)threads.emplace_back(run);}catch(const std::system_error&){/* finish on available workers */}
 run();
}
}
