#include "../../include/Service/EffectStatuses/Slowed.h"

#include <stdexcept>

Slowed::Slowed(int turns){
  if (turns <= 0){
    throw std::invalid_argument("Cannot create slowed status effect with non-positive turns");
  }
  this->turns = turns;
}

bool Slowed::merge(EffectStatus* other){
  if (dynamic_cast<Slowed*>(other) != nullptr){
    turns += other->left();
    return true;
  }
  return false;
}

CommandResult::FailureReason Slowed::blocks_movement() const{
  return CommandResult::FailureReason::Slowed;
}

bool Slowed::tick_end_of_turn(){
  turns--;
  return turns >= 0;
}
