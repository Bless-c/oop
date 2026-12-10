#pragma once

#include "../RandomGameFieldGenerator.h"

template <int MaxLevels>
class RandomLevelGenerator : public RandomGameFieldGenerator{
  public:
    bool has_next_level(int current_level) const override {
      return current_level < MaxLevels;
    }
};
