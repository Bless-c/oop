#pragma once

#include "../Models/Robot.h"
#include "RobotAbilities/RobotAbility.h"
#include "RobotAbilities/Beam.h"
#include "RobotAbilities/PhaseShift.h"
#include "RobotAbilities/Reboot.h"
#include "RobotAbilities/Shockwave.h"

#include <array>
#include <vector>

class RobotAbilityCaster{
  inline static std::array<RobotAbility*, 4> abilities = {new Beam(), new PhaseShift(), new Reboot(), new Shockwave()};

  public:
    ~RobotAbilityCaster();
    static CommandResult cast_ability(std::string name, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args);
    static RobotAbility* find_ability_by_name(std::string name);
    static std::vector<std::string> get_abilities_names();
    static WorldMutation::Event form_ability_event(std::string name, bool is_upgrade);
};
