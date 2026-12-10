#pragma once

#include "RobotAbility.h"

class Shockwave : public RobotAbility{
  public:
    static constexpr int ENERGY_COST = 30;
    static constexpr int DAMAGE = 20;

    static constexpr int BASE_RADIUS = 1;

    // radius(L) = BASE_RADIUS + (level - 1) * RADIUS_PER_LEVEL_SCALE_FACTOR;
    static constexpr int RADIUS_PER_LEVEL_SCALE_FACTOR = 1;

    CommandResult cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args) override;
    std::string get_name() override { return "shockwave.sh"; };
    std::string get_stats_description(int level) const;
};
