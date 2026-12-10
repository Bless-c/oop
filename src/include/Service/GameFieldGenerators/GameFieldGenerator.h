#pragma once

#include "../EffectStatuses/Overheat.h"
#include "../EffectStatuses/Overload.h"
#include "../EffectStatuses/Slowed.h"
#include "../EffectStatuses/Shield.h"
#include "../../Models/GameField.h"
#include "../Controllers/AiController.h"
#include "../Controllers/PlayerController.h"

class GameFieldGenerator{
  protected:
    std::vector<Controller*> controllers;
  public:
    virtual ~GameFieldGenerator() = default;
    virtual GameField* generate(int level) = 0;
    virtual bool has_next_level(int current_level) const = 0;
    std::vector<Controller*> get_controllers_on_field() { return controllers; }
};
