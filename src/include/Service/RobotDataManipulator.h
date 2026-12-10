#pragma once

#include "../Models/GameField.h"
#include "../Service/RobotAbilityCaster.h"

class Robot;

class RobotDataManipulator{
  Robot* robot;
  public:
    RobotDataManipulator(Robot* robot) { this->robot = robot; }
    CommandResult deal_damage(int value);
    CommandResult restore_health(int value);
    CommandResult move_to(GameField::Point position);

    CommandResult add_experience(int value);
    CommandResult level_up();

    CommandResult spend_action_points(int value);
    CommandResult spend_energy(int value);
    CommandResult spend_ability_points(int value);

    CommandResult learn_ability(std::string name);
    CommandResult upgrade_ability(std::string name);

    CommandResult add_effect_status(EffectStatus* status);
};
