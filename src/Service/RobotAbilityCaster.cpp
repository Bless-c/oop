#include "../include/Service/RobotAbilityCaster.h"

#include <stdexcept>

RobotAbilityCaster::~RobotAbilityCaster(){
  for (int i = 0; i < abilities.size(); i++){
    delete abilities[i];
  }
}

CommandResult RobotAbilityCaster::cast_ability(std::string name, Robot* robot, std::optional<GameField::Point> point, std::vector<std::string> args){
  std::unordered_map<std::string, int> abilities_levels = robot->get_abilities();
  if (!abilities_levels.contains(name)){
    return CommandResult(CommandResult::FailureReason::AbilityNotLearned, {});
  }
  
  for (auto ability : abilities){
    if (ability->get_name() == name){
      return ability->cast(abilities_levels[name], robot, point, args);
    }
  }
  return CommandResult(CommandResult::FailureReason::AbilityNotFound, {});
}

RobotAbility* RobotAbilityCaster::find_ability_by_name(std::string name){
  for (auto ability : abilities){
    if (ability->get_name() == name){
      return ability;
    }
  }
  return nullptr;
}

std::vector<std::string> RobotAbilityCaster::get_abilities_names(){
  std::vector<std::string> names;
  for (auto ability : abilities){
    names.push_back(ability->get_name());
  }
  return names;
}

WorldMutation::Event RobotAbilityCaster::form_ability_event(std::string name, bool is_upgrade){
  if (name == abilities[0]->get_name()) return is_upgrade ? WorldMutation::Event::UpgradedBeam : WorldMutation::Event::LearnedBeam;
  if (name == abilities[1]->get_name()) return is_upgrade ? WorldMutation::Event::UpgradedPhaseShift : WorldMutation::Event::LearnedPhaseShift;
  if (name == abilities[2]->get_name()) return is_upgrade ? WorldMutation::Event::UpgradedReboot : WorldMutation::Event::LearnedReboot;
  if (name == abilities[3]->get_name()) return is_upgrade ? WorldMutation::Event::UpgradedShockwave : WorldMutation::Event::LearnedShockwave;
  return WorldMutation::Event::Fail;
}
