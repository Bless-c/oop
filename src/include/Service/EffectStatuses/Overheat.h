#pragma once

#include "EffectStatus.h"

class Overheat : public EffectStatus{
  int turns;
  public:
    static constexpr int BASE_DAMAGE_PER_TURN = 10;

    Overheat(int turns);
    int left() const override { return turns; }

    bool merge(EffectStatus* other) override;
    EffectStatus* clone() const override { return new Overheat(turns); }

    int tick_damage_end_of_turn() override;
    
    WorldMutation::Event event_on_creation() const override { return WorldMutation::Event::AddedStatusOverheat; }
    WorldMutation::Event event_on_removal() const override { return WorldMutation::Event::RemovedStatusOverheat; }
    WorldMutation::Event event_on_trigger() const override { return WorldMutation::Event::OverheatDamageTaken; }
};
