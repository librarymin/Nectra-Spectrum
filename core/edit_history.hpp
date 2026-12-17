#pragma once
#include "timeline.hpp"
#include <deque>
namespace prism {
// A single editor action commits a whole bounded timeline snapshot.
// Undo/redo is deliberately independent of live audio and render state.
class TimelineHistory {
 Timeline current_;
 std::deque<Timeline> past_,future_;
 static constexpr size_t limit=32;
public:
 void reset(const Timeline& t){current_=t;past_.clear();future_.clear();}
 bool record(const Timeline& t){
  if(t==current_)return false;
  past_.push_back(current_);if(past_.size()>limit)past_.pop_front();
  current_=t;future_.clear();return true;
 }
 bool canUndo()const{return !past_.empty();}
 bool canRedo()const{return !future_.empty();}
 size_t undoCount()const{return past_.size();}
 bool undo(Timeline& target){
  if(!canUndo())return false;
  future_.push_back(current_);current_=std::move(past_.back());past_.pop_back();target=current_;return true;
 }
 bool redo(Timeline& target){
  if(!canRedo())return false;
  past_.push_back(current_);current_=std::move(future_.back());future_.pop_back();target=current_;return true;
 }
};
}
