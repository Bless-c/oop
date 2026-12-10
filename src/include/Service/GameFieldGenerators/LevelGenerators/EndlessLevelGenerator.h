#pragma once

#include "../RandomGameFieldGenerator.h"

class EndlessLevelGenerator : public RandomGameFieldGenerator{
  public:
    bool has_next_level(int current_level) const override;
};
