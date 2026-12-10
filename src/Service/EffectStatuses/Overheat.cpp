#include "../../include/Service/EffectStatuses/Overheat.h"

#include <stdexcept>

Overheat::Overheat(int turns){
  if (turns <= 0){
    throw std::invalid_argument("Overheat turns should be greater than 0");
  }
  this->turns = turns;
}

bool Overheat::merge(EffectStatus* other){
  if (dynamic_cast<Overheat*>(other) != nullptr){
    turns += other->left();
    return true;
  }
  return false;
}

int Overheat::tick_damage_end_of_turn(){
  turns--;
  return BASE_DAMAGE_PER_TURN;
}
