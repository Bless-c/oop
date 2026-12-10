#pragma once

#include "RobotAbility.h"

class PhaseShift : public RobotAbility{
  public:
    static constexpr int BASE_ENERGY_COST = 35;
    static constexpr int MIN_ENERGY_COST = 10;

    // energy_cost(L) = max(BASE_ENERGY_COST - (level - 1) * ENERGY_REDUCE_PER_LEVEL_SCALE, MIN_ENERGY_COST);
    static constexpr int ENERGY_REDUCE_PER_LEVEL_SCALE = 5;
    static constexpr int RANGE = 5;

    CommandResult cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args) override;
    std::string get_name() override { return "phase_shift.sh"; };
    std::string get_stats_description(int level) const;
};
