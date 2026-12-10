#include "../../include/Service/RobotAbilities/Shockwave.h"
#include "../../include/Models/Robot.h"
#include "../../include/Service/RobotDataManipulator.h"
#include "../../include/Service/EffectStatuses/Overload.h"

CommandResult Shockwave::cast(int level, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args){
  int energy_cost = ENERGY_COST;
  if (robot->get_energy() < energy_cost){
    return CommandResult(CommandResult::FailureReason::NotEnoughEnergy, {});
  }

  CommandResult result;

  int damage = DAMAGE;
  int radius = BASE_RADIUS + (level - 1) * RADIUS_PER_LEVEL_SCALE_FACTOR;

  RobotDataManipulator* manipulator = robot->get_data_manipulator();
  manipulator->spend_energy(energy_cost);

  WorldMutation mutation(WorldMutation::Event::CastedShockwave, robot, radius, robot->get_position());
  result.mutations.push_back(mutation);
  
  GameField* gamefield = robot->get_gamefield();
  GameField::Point position = robot->get_position();
  for (int x = position.x - radius; x <= position.x + radius; x++) {
    for (int y = position.y - radius; y <= position.y + radius; y++) {
      if (x < 0 || x >= gamefield->get_x_size() || y < 0 || y >= gamefield->get_y_size()) {
        continue;
      }
      if (x == position.x && y == position.y) {
        continue;
      }
      if (GameField::get_distance(position, GameField::Point(x, y)) > radius) {
        continue;
      }

      GameField::Cell& cell = gamefield->get_cell(x, y);
      if (cell.is_occupied()) {
        Robot* target = cell.get_robot();
        RobotDataManipulator* target_manipulator = target->get_data_manipulator();
        for (WorldMutation manipulator_mutation : target_manipulator->deal_damage(damage).mutations){
          result.mutations.push_back(manipulator_mutation);
        }
        for (WorldMutation manipulator_mutation : target_manipulator->add_effect_status(new Overload()).mutations){
          result.mutations.push_back(manipulator_mutation);
        }
        if (!target->is_alive()){
          manipulator->add_experience(robot->get_experience_for_kill(*target));
        }
      }
    }
  }

  return result;
}

std::string Shockwave::get_stats_description(int level) const {
  int r = static_cast<int>(BASE_RADIUS + (level - 1) * RADIUS_PER_LEVEL_SCALE_FACTOR);
  return "Cost: " + std::to_string(ENERGY_COST) + " EP | AOE Damage: " + std::to_string(DAMAGE) + " | Radius: " + std::to_string(r);
}
