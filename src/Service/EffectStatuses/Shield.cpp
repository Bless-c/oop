#include "../../include/Service/EffectStatuses/Shield.h"

#include <algorithm>
#include <stdexcept>

Shield::Shield(int value){
  if (value <= 0){
    throw std::invalid_argument("Cannot create shield with non-positive value");
  }
  this->value = value;
}

bool Shield::merge(EffectStatus* other){
  if (dynamic_cast<Shield*>(other) != nullptr){
    this->value += other->left();
    return true;
  }
  return false;
}

int Shield::absorb_damage(int incoming_damage){
  int blocked = std::min(value, incoming_damage);
  value -= blocked;
  return -blocked;
}
