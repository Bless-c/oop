#include "../../include/Service/RobotAbilities/Beam.h"
#include "../../include/Models/Robot.h"
#include "../../include/Service/RobotDataManipulator.h"
#include "../../include/Service/EffectStatuses/Overheat.h"

CommandResult Beam::cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args){
  if (!point.has_value()){
    return CommandResult(CommandResult::FailureReason::NotEnoughArguments, {});
  }
  
  int energy_cost = ENERGY_COST;
  if (robot->get_energy() < energy_cost){
    return CommandResult(CommandResult::FailureReason::NotEnoughEnergy, {});
  }

  if (GameField::get_distance(robot->get_position(), *point) > RANGE){
    return CommandResult(CommandResult::FailureReason::OutOfRange, {});
  }
  
  int damage = static_cast<int>(BASE_DAMAGE + (level - 1) * DAMAGE_PER_LEVEL_SCALE_FACTOR);
  CommandResult result;
  
  GameField::Cell& cell = robot->get_gamefield()->get_cell(*point);
  Robot* target = cell.get_robot();
  if (target == nullptr){
    return CommandResult(CommandResult::FailureReason::EmptyCell, {});
  }

  RobotDataManipulator* manipulator = target->get_data_manipulator();
  CommandResult manipulator_result_damage = manipulator->deal_damage(damage);
  CommandResult manipulator_result_status = manipulator->add_effect_status(new Overheat(3));
  
  manipulator = robot->get_data_manipulator();
  if (!target->is_alive()){
    manipulator->add_experience(robot->get_experience_for_kill(*target));
  }
  manipulator->spend_energy(energy_cost);

  WorldMutation mutation(WorldMutation::Event::CastedBeam, robot, damage, *point);
  result.mutations.push_back(mutation);

  for (WorldMutation manipulator_mutation : manipulator_result_damage.mutations){
    result.mutations.push_back(manipulator_mutation);
  }

  for (WorldMutation manipulator_mutation : manipulator_result_status.mutations){
    result.mutations.push_back(manipulator_mutation);
  }

  return result;
}

std::string Beam::get_stats_description(int level) const {
  int dmg = static_cast<int>(BASE_DAMAGE + (level - 1) * DAMAGE_PER_LEVEL_SCALE_FACTOR);
  return "Cost: " + std::to_string(ENERGY_COST) + " EP | Damage: " + std::to_string(dmg) + " | Range: " + std::to_string(RANGE);
}
