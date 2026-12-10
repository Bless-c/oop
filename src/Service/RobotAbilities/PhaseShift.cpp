#include "../../include/Service/RobotAbilities/PhaseShift.h"
#include "../../include/Models/Robot.h"
#include "../../include/Service/RobotDataManipulator.h"

#include <algorithm>

CommandResult PhaseShift::cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args){
  if (!point.has_value()){
    return CommandResult(CommandResult::FailureReason::NotEnoughArguments, {});
  }
  
  int energy_cost = static_cast<int>(std::max(BASE_ENERGY_COST - (level - 1) * ENERGY_REDUCE_PER_LEVEL_SCALE, MIN_ENERGY_COST));
  if (robot->get_energy() < energy_cost){
    return CommandResult(CommandResult::FailureReason::NotEnoughEnergy, {});
  }

  if (GameField::get_distance(robot->get_position(), *point) > RANGE){
    return CommandResult(CommandResult::FailureReason::OutOfRange, {});
  }
  
  CommandResult result;
  
  GameField::Cell& cell = robot->get_gamefield()->get_cell(*point);
  if (!cell.is_passable()){
    return CommandResult(CommandResult::FailureReason::ImpassableCell, {});
  }
  if (cell.is_occupied()){
    return CommandResult(CommandResult::FailureReason::AlreadyOccupied, {});
  }

  RobotDataManipulator* manipulator = robot->get_data_manipulator();
  CommandResult manipulator_result = manipulator->move_to(*point);
  manipulator->spend_energy(energy_cost);

  WorldMutation mutation(WorldMutation::Event::CastedPhaseShift, robot, energy_cost, *point);
  result.mutations.push_back(mutation);

  for (WorldMutation manipulator_mutation : manipulator_result.mutations){
    result.mutations.push_back(manipulator_mutation);
  }

  return result;
}

std::string PhaseShift::get_stats_description(int level) const {
  int cost = std::max(BASE_ENERGY_COST - (level - 1) * ENERGY_REDUCE_PER_LEVEL_SCALE, MIN_ENERGY_COST);
  return "Cost: " + std::to_string(cost) + " EP | Teleport Range: " + std::to_string(RANGE);
}
