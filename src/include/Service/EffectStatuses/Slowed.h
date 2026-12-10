#pragma once

#include "EffectStatus.h"

class Slowed : public EffectStatus{
  int turns;
  public:
    Slowed(int turns);
    
    int left() const override { return turns; }
    
    bool merge(EffectStatus* other) override;
    EffectStatus* clone() const override { return new Slowed(turns); }

    CommandResult::FailureReason blocks_movement() const override;
    bool tick_end_of_turn() override;

    WorldMutation::Event event_on_creation() const override { return WorldMutation::Event::AddedStatusSlowed; }
    WorldMutation::Event event_on_removal() const override { return WorldMutation::Event::RemovedStatusSlowed; }
    WorldMutation::Event event_on_trigger() const override { return WorldMutation::Event::Slowed; }
};
