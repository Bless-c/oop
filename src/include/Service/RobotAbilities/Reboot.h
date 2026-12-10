#pragma once

#include "RobotAbility.h"

class Reboot : public RobotAbility{
  public:
    static constexpr int ENERGY_COST = 20;
    static constexpr int BASE_HEALTH_RESTORE = 25;
  
    // health_restore(L) = BASE_HEALTH_RESTORE + (level - 1) * HEALTH_RESTORE_PER_LEVEL_SCALE_FACTOR;
    static constexpr double HEALTH_RESTORE_PER_LEVEL_SCALE_FACTOR = 8;

    CommandResult cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args) override;
    std::string get_name() override { return "reboot.sh"; };
    std::string get_stats_description(int level) const;
};
