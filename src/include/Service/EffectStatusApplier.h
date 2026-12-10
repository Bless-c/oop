#pragma once

#include "../DTO/CommandResult.h"
#include "../DTO/Command.h"

class EffectStatusApplier{
  public:
    static CommandResult apply(WorldMutation mutation);
    static CommandResult apply(Robot* bot, const Command& command);
    static CommandResult apply_end_of_turn(Robot* bot);
};
