#pragma once

#include "../Enums/Interrupt.h"
#include "CommandResult.h"

#include <vector>

struct TurnResult{
  Interrupt interruption = Interrupt::OK;
  std::vector<CommandResult> results {};
  Robot* bot = nullptr;
};
