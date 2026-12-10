#pragma once

#include "../DTO/CommandResult.h"
#include "../DTO/Command.h"

#include <optional>

class CommandExecutor{
  static std::optional<GameField::Point> resolve_target_point(Robot* bot, const std::vector<std::string>& args, CommandResult::FailureReason& failure);
  
  static CommandResult execute_move(Robot* bot, const Command& command);
  static CommandResult execute_attack(Robot* bot, const Command& command);
  static CommandResult execute_repair(Robot* bot, const Command& command);
  static CommandResult execute_upgrade(Robot* bot);
  static CommandResult execute_interact(Robot* bot, const Command& command);

  static CommandResult execute_learn_ability(Robot* bot, const Command& command);
  static CommandResult execute_upgrade_ability(Robot* bot, const Command& command);
  static CommandResult execute_ability(Robot* bot, const Command& command);

  public:
    static CommandResult execute(Robot* bot, const Command& command);
};
