#pragma once

#include "GameFieldGenerator.h"

class RandomGameFieldGenerator : public GameFieldGenerator{
  static constexpr double PASSABLE_CELL_CHANCE = 0.8;
  static constexpr double EFFECT_STATUS_ON_CELL = 0.2;
  static constexpr double EFFECT_STATUSES_ON_CELL = 0.01;

  static constexpr double ENEMY_CHANCE = 0.1;
  static constexpr double ALLY_CHANCE = 0.1;

  std::string get_random_ability_to_learn();
  AiController::Behavior get_random_ai_behavior();
  EffectStatus* get_random_status_effect();
  bool is_field_connected(const std::vector<bool>& field, int width, int height);
  void setup_enemy(Robot* enemy, int enemy_level);

  public:
    GameField* generate(int level) override;
};
