#pragma once

#include "../../Models/GameField.h"
#include "../../DTO/CommandResult.h"

#include <optional>

class RobotAbility{
  public:
    virtual ~RobotAbility() = default;
    virtual CommandResult cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args) = 0;
    virtual std::string get_name() = 0;
    virtual std::string get_stats_description(int level) const = 0;
};
