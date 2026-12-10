#pragma once

#include "../../DTO/CommandResult.h"
#include "../../DTO/Command.h"

class EffectStatus{
  public:
    virtual ~EffectStatus() = default;

    virtual int left() const = 0;
    virtual bool is_expired() const { return left() <= 0; }

    virtual bool merge(EffectStatus* other) = 0;
    virtual EffectStatus* clone() const = 0;

    virtual CommandResult::FailureReason blocks_movement() const { return CommandResult::FailureReason::None; }
    virtual CommandResult::FailureReason blocks_ability() { return CommandResult::FailureReason::None; }
    virtual int absorb_damage(int incoming_damage) { return 0; }
    virtual int tick_damage_end_of_turn() { return 0; }
    virtual bool tick_end_of_turn() { return false; }

    virtual WorldMutation::Event event_on_creation() const = 0;
    virtual WorldMutation::Event event_on_removal() const = 0;
    virtual WorldMutation::Event event_on_trigger() const = 0;
};
