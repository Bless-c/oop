#include "../../include/Service/EffectStatuses/Overload.h"

Overload::Overload(int count){
  overloads = count;
}

bool Overload::merge(EffectStatus* other){
  if (dynamic_cast<Overload*>(other) != nullptr){
    overloads += other->left();
    return true;
  }
  return false;
}

CommandResult::FailureReason Overload::blocks_ability(){
  overloads = 0;
  return CommandResult::FailureReason::Overloaded;
}
