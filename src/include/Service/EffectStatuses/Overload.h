#pragma once

#include "EffectStatus.h"

class Overload : public EffectStatus{
  int overloads;
  public:
    static constexpr int ENERGY_CONSUME_ON_CAST = 20;

    explicit Overload(int count = 1);

    int left() const override { return overloads; }

    bool merge(EffectStatus* other) override;
    EffectStatus* clone() const override { return new Overload(overloads); }

    CommandResult::FailureReason blocks_ability() override;

    WorldMutation::Event event_on_creation() const override { return WorldMutation::Event::AddedStatusOverloaded; }
    WorldMutation::Event event_on_removal() const override { return WorldMutation::Event::RemovedStatusOverloaded; }
    WorldMutation::Event event_on_trigger() const override { return WorldMutation::Event::Overloaded; }
};
