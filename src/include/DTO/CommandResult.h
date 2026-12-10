#pragma once

#include "WorldMutation.h"

#include <vector>

struct CommandResult{
  enum class FailureReason {
    None,
    NotEnoughArguments, WrongArguments,
    APLeft,
    NotEnoughAP, NotEnoughAbilityPoints, NotEnoughEnergy, NotEnoughExperience,
    OutOfRange, EmptyCell,
    TargetDead,
    ImpassableCell, AlreadyOccupied,
    AbilityNotFound, AbilityNotLearned, AbilityAlreadyLearned,
    Slowed, Overloaded
  };

  FailureReason failure = FailureReason::None;
  std::vector<WorldMutation> mutations;
};
