#include "../include/Service/EffectStatusApplier.h"
#include "../include/Service/EffectStatuses/EffectStatus.h"
#include "../include/Service/EffectStatuses/Overload.h"
#include "../include/Models/Robot.h"
#include "../include/Service/RobotDataManipulator.h"

#include <algorithm>

CommandResult EffectStatusApplier::apply(WorldMutation mutation){
  CommandResult result;
  Robot* bot = mutation.bot;
  auto statuses = bot->get_effect_statuses();
  std::vector<EffectStatus*> to_remove;

  if (mutation.event == WorldMutation::Event::DamageTaken){
    for (EffectStatus* status : statuses){
      int value = status->absorb_damage(mutation.value);

      if (value != 0) {
        mutation.value -= value;
        result.mutations.push_back(WorldMutation(status->event_on_trigger(), bot, value, bot->get_position()));

        if (status->is_expired()) {
          result.mutations.push_back(WorldMutation(status->event_on_removal(), bot, 0, bot->get_position()));
          to_remove.push_back(status);
        }
      }
    }
  }
  
  auto& real_statuses = bot->get_effect_statuses();
  for (EffectStatus* status : to_remove){
    std::erase(real_statuses, status);
    delete status;
  }

  return result;
}

CommandResult EffectStatusApplier::apply(Robot* bot, const Command& command){
  CommandResult result;
  auto statuses = bot->get_effect_statuses();
  std::vector<EffectStatus*> to_remove;

  for (EffectStatus* status : statuses){
    auto& current_real = bot->get_effect_statuses();
    if (std::find(current_real.begin(), current_real.end(), status) == current_real.end()){
      continue;
    }

    if (command.instruction == Command::Instruction::Cast){
      auto reason = status->blocks_ability();
      if (reason != CommandResult::FailureReason::None){
        result.failure = reason;
        result.mutations.push_back(WorldMutation(status->event_on_trigger(), bot, status->left(), bot->get_position()));
        
        if (reason == CommandResult::FailureReason::Overloaded){
          CommandResult manipulator_result = bot->get_data_manipulator()->spend_energy(std::min(bot->get_energy(), Overload::ENERGY_CONSUME_ON_CAST));
          for (WorldMutation manipulator_mutation : manipulator_result.mutations){
            result.mutations.push_back(manipulator_mutation);
          }
        }

        if (status->is_expired()){
          result.mutations.push_back(WorldMutation(status->event_on_removal(), bot, 0, bot->get_position()));
          to_remove.push_back(status);
        }

        break;
      }
    } else if (command.instruction == Command::Instruction::Move){
        auto reason = status->blocks_movement();
        if (reason != CommandResult::FailureReason::None){
          result.failure = reason;
          result.mutations.push_back(WorldMutation(status->event_on_trigger(), bot, status->left(), bot->get_position()));
          break;
        }
    }
  }
  
  auto& real_statuses = bot->get_effect_statuses();
  for (EffectStatus* status : to_remove){
    if (std::erase(real_statuses, status) > 0) {
      delete status;
    }
  }

  return result;
}

CommandResult EffectStatusApplier::apply_end_of_turn(Robot* bot){
  CommandResult result;
  std::vector<EffectStatus*> to_remove;

  auto statuses = bot->get_effect_statuses();

  for (EffectStatus* status : statuses){
    auto& current_real = bot->get_effect_statuses();
    if (std::find(current_real.begin(), current_real.end(), status) == current_real.end()){
      continue;
    }

    int damage = status->tick_damage_end_of_turn();
    if (damage != 0){
      result.mutations.push_back(WorldMutation(status->event_on_trigger(), bot, damage, bot->get_position()));

      CommandResult manipulator_result = bot->get_data_manipulator()->deal_damage(damage);
      for (WorldMutation manipulator_mutation : manipulator_result.mutations){
        result.mutations.push_back(manipulator_mutation);
      }

      auto& after_dmg_real = bot->get_effect_statuses();
      if (std::find(after_dmg_real.begin(), after_dmg_real.end(), status) == after_dmg_real.end()) {
        continue;
      }
    }

    if (status->tick_end_of_turn()){
      result.mutations.push_back(WorldMutation(status->event_on_trigger(), bot, status->left(), bot->get_position()));
    }

    if (status->is_expired()){
      result.mutations.push_back(WorldMutation(status->event_on_removal(), bot, 0, bot->get_position()));
      to_remove.push_back(status);
    }
  }

  auto& real_statuses = bot->get_effect_statuses();
  for (EffectStatus* status : to_remove) {
    if (std::erase(real_statuses, status) > 0) {
      delete status;
    }
  }

  return result;
}
