#pragma once

#include "RobotAbility.h"

class Beam : public RobotAbility{
  public:
    static constexpr int ENERGY_COST = 20;
    static constexpr int BASE_DAMAGE = 25;

    // Damage(L) = BASE_DAMAGE + (level - 1) * DAMAGE_PER_LEVEL_SCALE_FACTOR
    static constexpr double DAMAGE_PER_LEVEL_SCALE_FACTOR = 5;

    static constexpr int RANGE = 3;

    CommandResult cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args) override;
    std::string get_name() override { return "beam.sh"; };
    std::string get_stats_description(int level) const;
};
