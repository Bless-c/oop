#include "../include/Service/CommandExecutor.h"
#include "../include/Models/Robot.h"
#include "../include/Service/RobotDataManipulator.h"
#include "../include/Service/RobotAbilityCaster.h"
#include "../include/Service/EffectStatusApplier.h"

std::optional<GameField::Point> CommandExecutor::resolve_target_point(Robot* bot, const std::vector<std::string>& args, CommandResult::FailureReason& failure){
  if (args.empty()){
    failure = CommandResult::FailureReason::NotEnoughArguments;
    return std::nullopt;
  }

  GameField::Point position = bot->get_position();
  if (args[0] == "left"){
    position.x--;
  } else if (args[0] == "right"){
    position.x++;
  } else if (args[0] == "down"){
    position.y++;
  } else if (args[0] == "up"){
    position.y--;
  } else if (args.size() == 2) {
    try {
      position.x = std::stoi(args[0]);
      position.y = std::stoi(args[1]);
    } catch (...){
      failure = CommandResult::FailureReason::WrongArguments;
      return std::nullopt;
    }
  } else {
    failure = CommandResult::FailureReason::WrongArguments;
    return std::nullopt;
  }

  GameField* field = bot->get_gamefield();
  if (position.x < 0 || position.x >= field->get_x_size() || position.y < 0 || position.y >= field->get_y_size()) {
    failure = CommandResult::FailureReason::OutOfRange;
    return std::nullopt;
  }

  return position;
}
    
CommandResult CommandExecutor::execute_move(Robot* bot, const Command& command){
  CommandResult result;

  if (bot->get_action_points_left() < 1){
    result.failure = CommandResult::FailureReason::NotEnoughAP;
    return result;
  }

  auto point = resolve_target_point(bot, command.args, result.failure);
  if (!point.has_value()){
    return result;
  }

  GameField::Cell& cell = bot->get_gamefield()->get_cell(*point);
  if (!cell.is_passable()){
    result.failure = CommandResult::FailureReason::ImpassableCell;
    return result;
  }
  if (cell.is_occupied()){
    result.failure = CommandResult::FailureReason::AlreadyOccupied;
    return result;
  }

  auto manipulator = bot->get_data_manipulator();
  CommandResult manipulator_result = manipulator->move_to(*point);
  manipulator->spend_action_points(1);

  WorldMutation mutation(WorldMutation::Event::Moved, bot, 1, *point);
  result.mutations.push_back(mutation);

  for (WorldMutation manipulator_mutation : manipulator_result.mutations){
    if (manipulator_mutation.event != WorldMutation::Event::Relocated){
      result.mutations.push_back(manipulator_mutation);
    }
  }
  return result;
}

CommandResult CommandExecutor::execute_attack(Robot* bot, const Command& command){
  CommandResult result;

  if (bot->get_action_points_left() < Robot::ACTION_POINTS_FOR_ATTACK){
    result.failure = CommandResult::FailureReason::NotEnoughAP;
    return result;
  }

  auto point = resolve_target_point(bot, command.args, result.failure);
  if (!point.has_value()){
    return result;
  }

  if (bot->get_attack_range() < GameField::get_distance(bot->get_position(), *point)){
    result.failure = CommandResult::FailureReason::OutOfRange;
    return result;
  }

  GameField::Cell& cell = bot->get_gamefield()->get_cell(*point);
  if (!cell.is_occupied()){
    result.failure = CommandResult::FailureReason::EmptyCell;
    return result;
  }

  Robot* target = cell.get_robot();
  if (target == nullptr || !target->is_alive()){
    result.failure = CommandResult::FailureReason::TargetDead;
    return result;
  }

  int hp_before = target->get_health();

  auto manipulator = target->get_data_manipulator();
  CommandResult manipulator_result = manipulator->deal_damage(bot->get_attack_damage());

  manipulator = bot->get_data_manipulator();
  manipulator->spend_action_points(Robot::ACTION_POINTS_FOR_ATTACK);

  WorldMutation mutation(WorldMutation::Event::Attacked, bot, hp_before - target->get_health(), *point);

  result.mutations.push_back(mutation);
  for (WorldMutation manipulator_mutation : manipulator_result.mutations){
    result.mutations.push_back(manipulator_mutation);
  }

  mutation.bot = target;
  if (!target->is_alive()){
    manipulator->add_experience(bot->get_experience_for_kill(*target));
  } else {
    manipulator->add_experience(bot->get_experience_for_attack());
  }

  return result;
}

CommandResult CommandExecutor::execute_repair(Robot* bot, const Command& command){
  CommandResult result;

  if (command.args.empty()){
    result.failure = CommandResult::FailureReason::NotEnoughArguments;
    return result;
  }

  if (command.args[0] == "self"){
    if (bot->get_action_points_left() < Robot::ACTION_POINTS_FOR_SELF_REPAIR){
      result.failure = CommandResult::FailureReason::NotEnoughAP;
      return result;
    }

    int hp_before = bot->get_health();
    auto manipulator = bot->get_data_manipulator();
    manipulator->restore_health(static_cast<int>(bot->get_repair_power() * Robot::REPAIR_SELF_SCALE_FACTOR));
    manipulator->spend_action_points(Robot::ACTION_POINTS_FOR_SELF_REPAIR);
  
    WorldMutation mutation(WorldMutation::Event::RepairedSelf, bot, bot->get_health() - hp_before, bot->get_position());
    result.mutations.push_back(mutation);
    return result;
  }

  if (bot->get_action_points_left() < Robot::ACTION_POINTS_FOR_REPAIR){
    result.failure = CommandResult::FailureReason::NotEnoughAP;
    return result;
  }

  auto point = resolve_target_point(bot, command.args, result.failure);
  if (!point.has_value()){
    return result;
  }

  if (bot->get_repair_range() < GameField::get_distance(bot->get_position(), *point)){
    result.failure = CommandResult::FailureReason::OutOfRange;
    return result;
  }

  GameField::Cell& cell = bot->get_gamefield()->get_cell(*point);
  Robot* target = cell.get_robot();

  if (target == nullptr || !target->is_alive()){
    result.failure = CommandResult::FailureReason::EmptyCell;
    return result;
  }
  
  int hp_before = target->get_health();
  auto manipulator = target->get_data_manipulator();
  CommandResult manipulator_result = manipulator->restore_health(bot->get_repair_power());

  manipulator = bot->get_data_manipulator();
  manipulator->spend_action_points(Robot::ACTION_POINTS_FOR_REPAIR);

  WorldMutation mutation(WorldMutation::Event::Repaired, bot, target->get_health() - hp_before, *point);
  result.mutations.push_back(mutation);

  for (WorldMutation manipulator_mutation : manipulator_result.mutations){
    result.mutations.push_back(manipulator_mutation);
  }
  return result;
}

CommandResult CommandExecutor::execute_upgrade(Robot* bot){
  CommandResult result;

  if (bot->get_action_points_left() < bot->get_action_points()){
    result.failure = CommandResult::FailureReason::NotEnoughAP;
    return result;
  }
  
  if (bot->get_experience() < bot->get_experience_for_next_level()){
    result.failure = CommandResult::FailureReason::NotEnoughExperience;
    return result;
  }

  auto manipulator = bot->get_data_manipulator();
  manipulator->level_up();
  manipulator->spend_action_points(bot->get_action_points());

  WorldMutation mutation(WorldMutation::Event::Upgraded, bot, bot->get_level(), bot->get_position());
  result.mutations.push_back(mutation);
  return result;
}

CommandResult CommandExecutor::execute_interact(Robot* bot, const Command& command){
  CommandResult result;

  auto point = resolve_target_point(bot, command.args, result.failure);
  if (!point.has_value()){
    return result;
  }

  GameField::Cell& cell = bot->get_gamefield()->get_cell(*point);
  if (!cell.is_occupied()){
    result.failure = CommandResult::FailureReason::EmptyCell;
    return result;
  }
  
  Robot* target = cell.get_robot();
  if (target == nullptr || !target->is_alive()){
    result.failure = CommandResult::FailureReason::TargetDead;
    return result;
  }

  if (target->get_team() != bot->get_team()){
    result = execute_attack(bot, command);
  } else {
    result = execute_repair(bot, command);
  }

  return result;
}

CommandResult CommandExecutor::execute_learn_ability(Robot* bot, const Command& command){
  if (command.args.empty()){
    return CommandResult(CommandResult::FailureReason::NotEnoughArguments, {});
  }

  RobotDataManipulator* manipulator = bot->get_data_manipulator();
  return manipulator->learn_ability(command.args[0]);
}

CommandResult CommandExecutor::execute_upgrade_ability(Robot* bot, const Command& command){
  if (command.args.empty()){
    return CommandResult(CommandResult::FailureReason::NotEnoughArguments, {});
  }

  RobotDataManipulator* manipulator = bot->get_data_manipulator();
  return manipulator->upgrade_ability(command.args[0]);
}

CommandResult CommandExecutor::execute_ability(Robot* bot, const Command& command){
  if (command.args.empty()){
    return CommandResult(CommandResult::FailureReason::NotEnoughArguments, {});
  }

  std::optional<GameField::Point> point;
  if (command.args.size() >= 2){
    CommandResult::FailureReason stub;
    point = resolve_target_point(bot, {command.args.begin() + 1, command.args.end()}, stub);
  }

  return RobotAbilityCaster::cast_ability(command.args[0], bot, point, {});
}

CommandResult CommandExecutor::execute(Robot* bot, const Command& command){
  CommandResult result = EffectStatusApplier::apply(bot, command);
  if (result.failure != CommandResult::FailureReason::None){
    return result;
  }

  switch (command.instruction) {
    case Command::Instruction::Move:
      return execute_move(bot, command);
    case Command::Instruction::Attack:
      return execute_attack(bot, command);
    case Command::Instruction::Repair:
      return execute_repair(bot, command);
    case Command::Instruction::Upgrade:
      return execute_upgrade(bot);
    case Command::Instruction::Interact:
      return execute_interact(bot, command);
    case Command::Instruction::Cast:
      return execute_ability(bot, command);
    case Command::Instruction::LearnAbility:
      return execute_learn_ability(bot, command);
    case Command::Instruction::UpgradeAbility:
      return execute_upgrade_ability(bot, command);
    default:
      throw std::logic_error("Unknown command");
  }
}
                                    
