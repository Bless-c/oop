#pragma once

#include "../Models/GameField.h"

struct WorldMutation{
  enum class Event{
    DamageTaken,
    HealthRestored,
    ExperienceGained,
    Relocated,
    APConsumed,
    AbilityPointsConsumed,
    EnergyConsumed,
    Died,

    Moved,
    Attacked,
    Repaired,
    RepairedSelf,
    Upgraded,

    LearnedBeam,
    LearnedPhaseShift,
    LearnedReboot,
    LearnedShockwave,

    UpgradedBeam,
    UpgradedPhaseShift,
    UpgradedReboot,
    UpgradedShockwave,

    CastedBeam,
    CastedPhaseShift,
    CastedReboot,
    CastedShockwave,

    DamageBlockedByShield,
    OverheatDamageTaken,
    Overloaded,
    Slowed,

    RemovedStatusSlowed,
    RemovedStatusShield,
    RemovedStatusOverloaded,
    RemovedStatusOverheat,

    AddedStatusSlowed,
    AddedStatusShield,
    AddedStatusOverloaded,
    AddedStatusOverheat,

    EndOfTurn,

    Fail
  };

  Event event;
  Robot* bot;
  int value = 0;
  GameField::Point point;
};
