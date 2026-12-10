#pragma once

#include "EffectStatus.h"

class Shield : public EffectStatus{
  int value;
  public:
    Shield(int value);
    
    int left() const override { return value; }
    
    bool merge(EffectStatus* other) override;
    EffectStatus* clone() const override { return new Shield(value); }

    int absorb_damage(int incoming_damage) override;

    WorldMutation::Event event_on_creation() const override { return WorldMutation::Event::AddedStatusShield; }
    WorldMutation::Event event_on_removal() const override { return WorldMutation::Event::RemovedStatusShield; }
    WorldMutation::Event event_on_trigger() const override { return WorldMutation::Event::DamageBlockedByShield; }
};
