#include "../../include/Service/RobotAbilities/Reboot.h"
#include "../../include/Models/Robot.h"
#include "../../include/Service/RobotDataManipulator.h"
#include "../../include/Service/EffectStatuses/Shield.h"

CommandResult Reboot::cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args){
  int energy_cost = ENERGY_COST;
  if (robot->get_energy() < energy_cost){
    return CommandResult(CommandResult::FailureReason::NotEnoughEnergy, {});
  }

  int heal = static_cast<int>(BASE_HEALTH_RESTORE + (level - 1) * HEALTH_RESTORE_PER_LEVEL_SCALE_FACTOR);
  CommandResult result;
  
  RobotDataManipulator* manipulator = robot->get_data_manipulator();
  CommandResult manipulator_result = manipulator->restore_health(heal);
  manipulator->spend_energy(energy_cost);

  WorldMutation mutation(WorldMutation::Event::CastedReboot, robot, heal, robot->get_position());
  result.mutations.push_back(mutation);

  for (WorldMutation manipulator_mutation : manipulator_result.mutations){
    result.mutations.push_back(manipulator_mutation);
  }

  int overheal = heal - manipulator_result.mutations[0].value;
  if (overheal > 0){
    CommandResult manipulator_result = manipulator->add_effect_status(new Shield(overheal));
    for (WorldMutation manipulator_mutation : manipulator_result.mutations){
      result.mutations.push_back(manipulator_mutation);
    }
  }

  return result;
}

std::string Reboot::get_stats_description(int level) const {
  int heal = static_cast<int>(BASE_HEALTH_RESTORE + (level - 1) * HEALTH_RESTORE_PER_LEVEL_SCALE_FACTOR);
  return "Cost: " + std::to_string(ENERGY_COST) + " EP | Self-Heal: +" + std::to_string(heal) + " HP";
}
