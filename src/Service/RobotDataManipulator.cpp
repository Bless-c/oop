#include "../include/Service/RobotDataManipulator.h"
#include "../include/Models/Robot.h"
#include "../include/Service/EffectStatusApplier.h"
#include "../include/Service/EffectStatuses/EffectStatus.h"

#include <cmath>

CommandResult RobotDataManipulator::deal_damage(int value){
  if (!robot->is_alive()){
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }

  CommandResult result;

  CommandResult effect_status_result = EffectStatusApplier::apply(WorldMutation(WorldMutation::Event::DamageTaken, robot, value, robot->get_position()));
  if (!effect_status_result.mutations.empty()){
    for (WorldMutation effect_status_mutation : effect_status_result.mutations){
      value += effect_status_mutation.value;
      result.mutations.push_back(effect_status_mutation);
    }
  }
  if (value == 0){
    return result;
  }

  int hp_before = robot->get_health();
  robot->set_health(std::max(robot->get_health() - value, 0));
  WorldMutation mutation(WorldMutation::Event::DamageTaken, robot, hp_before - robot->get_health(), robot->get_position());
  if (robot->get_health() == 0){
    mutation.event = WorldMutation::Event::Died;
  }
  result.mutations.push_back(mutation);
  return result;
}

CommandResult RobotDataManipulator::restore_health(int value){
  if (!robot->is_alive()){
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }

  CommandResult result;

  int hp_before = robot->get_health();
  robot->set_health(std::min(robot->get_max_health(), value + robot->get_health()));
  WorldMutation mutation(WorldMutation::Event::HealthRestored, robot, robot->get_health() - hp_before, robot->get_position());
  result.mutations.push_back(mutation);
  return result;
}

CommandResult RobotDataManipulator::move_to(GameField::Point position){
  if (!robot->is_alive()){
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }
  
  CommandResult result;

  robot->set_position(position);
  WorldMutation mutation(WorldMutation::Event::Relocated, robot, 0, position);
  result.mutations.push_back(mutation);

  GameField::Cell& cell = robot->get_gamefield()->get_cell(position);
  std::vector<EffectStatus*> statuses = cell.get_statuses();
  for (auto status : statuses){
    for (WorldMutation mutation : add_effect_status(status->clone()).mutations){
      result.mutations.push_back(mutation);
    }
  }
  cell.remove_random_status();
  return result;
}

CommandResult RobotDataManipulator::add_experience(int value){
  if (value <= 0){
    throw std::invalid_argument("Experience value should be greater than 0");
  }
  if (!robot->is_alive()){
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }
  
  CommandResult result;
  
  int xp_before = robot->get_experience();
  robot->set_experience(robot->get_experience() + value);
  WorldMutation mutation(WorldMutation::Event::ExperienceGained, robot, robot->get_experience() - xp_before, robot->get_position());
  result.mutations.push_back(mutation);
  return result;
}

CommandResult RobotDataManipulator::level_up(){
  if (!robot->is_alive()){
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }
  if (robot->get_action_points() != robot->get_action_points_left()){
    return CommandResult(CommandResult::FailureReason::NotEnoughAP, {});
  }
  if (robot->get_experience() < robot->get_experience_for_next_level()){
    return CommandResult(CommandResult::FailureReason::NotEnoughExperience, {});
  }

  CommandResult result;

  robot->set_experience(robot->get_experience() - robot->get_experience_for_next_level());
  robot->set_ability_points(robot->get_ability_points() + 1);

  int old_max_health = robot->get_max_health();
  robot->set_level(robot->get_level() + 1);
  int hp_before = robot->get_health();
  robot->set_health(std::min(robot->get_max_health(), robot->get_max_health() - old_max_health + robot->get_health()));
  WorldMutation mutation(WorldMutation::Event::HealthRestored, robot, robot->get_health() - hp_before, robot->get_position());
  result.mutations.push_back(mutation);
  return result;
}

CommandResult RobotDataManipulator::spend_action_points(int value){
  if (value > robot->get_action_points_left() || value < 0){
    throw std::invalid_argument("Action points spend value should'nt be lower than 0 or greater than action_points_left");
  }
  if (!robot->is_alive()){
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }

  CommandResult result;

  robot->set_action_points_left(robot->get_action_points_left() - value);
  WorldMutation mutation(WorldMutation::Event::APConsumed, robot, value, robot->get_position());
  result.mutations.push_back(mutation);
  return result;
}

CommandResult RobotDataManipulator::spend_energy(int value){
  if (value > robot->get_energy() || value < 0){
    throw std::invalid_argument("Energy spend value should'nt be lower than 0 or greater than left energy");
  }
  if (!robot->is_alive()){
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }

  CommandResult result;
  robot->set_energy(robot->get_energy() - value);
  WorldMutation mutation(WorldMutation::Event::EnergyConsumed, robot, value, robot->get_position());
  result.mutations.push_back(mutation);
  return result;
}

CommandResult RobotDataManipulator::spend_ability_points(int value){
  if (robot->get_ability_points() < value || value < 0){
    throw std::invalid_argument("Ability points spend value should'nt be lower than 0 or greater than left ability_points");
  }
  if (!robot->is_alive()){
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }

  CommandResult result;
  WorldMutation mutation(WorldMutation::Event::AbilityPointsConsumed, robot, value, robot->get_position());
  robot->set_ability_points(robot->get_ability_points() - value);
  result.mutations.push_back(mutation);
  return result;
}

CommandResult RobotDataManipulator::learn_ability(std::string name){
  if (robot->get_ability_points() < 1){
    return CommandResult(CommandResult::FailureReason::NotEnoughAbilityPoints, {});
  }

  std::unordered_map<std::string, int>& abilities = robot->get_abilities();
  std::vector<std::string> abilities_names = RobotAbilityCaster::get_abilities_names();

  CommandResult result;
  for (auto ability_name : abilities_names){
    if (name == ability_name){
      if (!abilities.contains(name)){
        abilities[name] = 1;
        WorldMutation mutation(RobotAbilityCaster::form_ability_event(name, false), robot, 0, robot->get_position());
        result.mutations.push_back(mutation);
        spend_ability_points(1);
        return result;
      } else {
        return CommandResult(CommandResult::FailureReason::AbilityAlreadyLearned, {});
      }
    }
  }
  
  return CommandResult(CommandResult::FailureReason::AbilityNotFound, {});
}

CommandResult RobotDataManipulator::upgrade_ability(std::string name){
  if (robot->get_ability_points() < 1){
    return CommandResult(CommandResult::FailureReason::NotEnoughAbilityPoints, {});
  }
  std::unordered_map<std::string, int>& abilities = robot->get_abilities();
  std::vector<std::string> abilities_names = RobotAbilityCaster::get_abilities_names();

  CommandResult result;
  for (auto ability_name : abilities_names){
    if (name == ability_name && abilities.contains(name)){
      int value = ++abilities[name];
      WorldMutation mutation(RobotAbilityCaster::form_ability_event(name, true), robot, value, robot->get_position());
      result.mutations.push_back(mutation);
      spend_ability_points(1);
      return result;
    }
  }
  
  return CommandResult(CommandResult::FailureReason::AbilityNotFound, {});
}

CommandResult RobotDataManipulator::add_effect_status(EffectStatus* status) {
  if (!robot->is_alive()) {
    delete status;
    return CommandResult(CommandResult::FailureReason::TargetDead, {});
  }

  CommandResult result;
  auto& statuses = robot->get_effect_statuses();

  WorldMutation::Event event = status->event_on_creation();

  for (EffectStatus* existing : statuses) {
    if (existing->merge(status)){
      result.mutations.push_back(WorldMutation(event, robot, existing->left(), robot->get_position()));
      delete status;
      return result;
    }
  }

  statuses.push_back(status);
  result.mutations.push_back(WorldMutation(event, robot, status->left(), robot->get_position()));
  return result;
}
