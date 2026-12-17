#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <utility>
#include <algorithm>
namespace prism {
// Bounded FIFO: ownership moves across the render/encoder boundary.
// close() drains; cancel() drops pending work and wakes both ends.
template<class T> class FrameQueue {
 std::mutex lock_;
 std::condition_variable changed_;
 std::deque<T> entries_;
 size_t capacity_,maximum_=0;
 bool closed_=false,cancelled_=false;
public:
 explicit FrameQueue(size_t n):capacity_(std::max<size_t>(1,n)){}
 bool push(T value,const std::atomic_bool& stop){
  std::unique_lock lock(lock_);
  while(!closed_&&!cancelled_&&!stop&&entries_.size()>=capacity_)changed_.wait_for(lock,std::chrono::milliseconds(50));
  if(closed_||cancelled_||stop)return false;
  entries_.push_back(std::move(value));maximum_=std::max(maximum_,entries_.size());changed_.notify_all();return true;
 }
 bool pop(T& value,const std::atomic_bool& stop){
  std::unique_lock lock(lock_);
  while(entries_.empty()&&!closed_&&!cancelled_&&!stop)changed_.wait_for(lock,std::chrono::milliseconds(50));
  if(cancelled_||stop||entries_.empty())return false;
  value=std::move(entries_.front());entries_.pop_front();changed_.notify_all();return true;
 }
 void close(){std::lock_guard lock(lock_);closed_=true;changed_.notify_all();}
 void cancel(){std::lock_guard lock(lock_);cancelled_=true;entries_.clear();changed_.notify_all();}
 size_t highWater(){std::lock_guard lock(lock_);return maximum_;}
};
inline size_t frameQueueCapacity(size_t frameBytes){return std::clamp<size_t>((64ull*1024*1024)/std::max<size_t>(1,frameBytes),1,3);}
}
