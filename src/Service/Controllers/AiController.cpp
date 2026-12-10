#include "../../include/Service/Controllers/AiController.h"
#include "../../include/Models/Robot.h"
#include "../../include/Models/GameField.h"
#include "../../include/DTO/Command.h"
#include "../../include/Enums/Team.h"
#include "../../include/Service/RobotDataManipulator.h"

#include <queue>
#include <vector>
#include <algorithm>

AiController::AiController(Robot* robot) : Controller(robot) {}

AiController::AiController(Robot* robot, Behavior behavior) : Controller(robot), behavior(behavior) {}

void AiController::set_behavior(Behavior behavior) {
  this->behavior = behavior;
}

std::string AiController::direction_to_string(Direction direction) {
  switch (direction) {
    case Direction::left: return "left";
    case Direction::right: return "right";
    case Direction::up: return "up";
    case Direction::down: return "down";
  }
  return "unknown";
}

bool AiController::has_ability(std::string name) {
  return bot->get_abilities().contains(name);
}

Robot* AiController::find_nearby_target_to_interact(bool ally) {
  if (bot == nullptr || !bot->is_alive() || gamefield == nullptr) {
    return nullptr;
  }

  GameField::Point pos = bot->get_position();
  int range = (ally ? bot->get_repair_range() : bot->get_attack_range());

  for (int d = 1; d <= range; d++) {
    for (int dx = -d; dx <= d; dx++) {
      int dy = d - std::abs(dx);

      for (int i = 0; i < 2; i++) {
        int sign = (i == 0) ? 1 : -1;
        int target_x = pos.x + dx;
        int target_y = pos.y + sign * dy;

        if (target_x < 0 || target_x >= gamefield->get_x_size() || 
            target_y < 0 || target_y >= gamefield->get_y_size()) {
          continue;
        }

        GameField::Cell& cell = gamefield->get_cell(target_x, target_y);
        if (cell.is_occupied()) {
          Robot* target = cell.get_robot();
          if (target != nullptr && target->is_alive() && 
              ((ally && bot->get_team() == target->get_team()) || 
               (!ally && bot->get_team() != target->get_team()))) {
            return target;
          }
        }
      }
    }
  }

  return nullptr;
}

Robot* AiController::find_closest_target_to_move(bool ally) {
  if (bot == nullptr || !bot->is_alive() || gamefield == nullptr) {
    return nullptr;
  }

  const GameField::Point start = bot->get_position();
  const int x_size = gamefield->get_x_size();
  const int y_size = gamefield->get_y_size();

  const int dx[4] = {-1, 1, 0, 0};
  const int dy[4] = {0, 0, -1, 1};

  std::vector<bool> visited(x_size * y_size, false);
  std::queue<GameField::Point> q;

  q.push(start);
  visited[start.y * x_size + start.x] = true;

  while (!q.empty()) {
    GameField::Point current = q.front();
    q.pop();

    for (int i = 0; i < 4; i++) {
      int nx = current.x + dx[i];
      int ny = current.y + dy[i];

      if (nx < 0 || nx >= x_size || ny < 0 || ny >= y_size) {
        continue;
      }

      int index = ny * x_size + nx;
      if (visited[index]) {
        continue;
      }
      visited[index] = true;

      GameField::Cell& cell = gamefield->get_cell(nx, ny);

      if (cell.is_occupied()) {
        Robot* target = cell.get_robot();
        if (target != nullptr && target->is_alive() && 
            ((ally && bot->get_team() == target->get_team()) || 
             (!ally && bot->get_team() != target->get_team()))) {
          return target;
        }
        continue;
      } else if (cell.is_passable()) {
        q.push(GameField::Point(nx, ny));
      }
    }
  }

  return nullptr;
}

Robot* AiController::find_closest_target_on_field(bool ally) {
  if (bot == nullptr || !bot->is_alive() || gamefield == nullptr) {
    return nullptr;
  }

  GameField::Point pos = bot->get_position();
  Robot* closest = nullptr;
  int best_distance = -1;

  for (int y = 0; y < gamefield->get_y_size(); y++) {
    for (int x = 0; x < gamefield->get_x_size(); x++) {
      GameField::Cell& cell = gamefield->get_cell(x, y);
      if (!cell.is_occupied()) {
        continue;
      }

      Robot* target = cell.get_robot();
      if (target == nullptr || target == bot || !target->is_alive()) {
        continue;
      }
      if ((ally && bot->get_team() != target->get_team()) || 
          (!ally && bot->get_team() == target->get_team())) {
        continue;
      }

      int distance = GameField::get_distance(pos, target->get_position());
      if (closest == nullptr || distance < best_distance) {
        closest = target;
        best_distance = distance;
      }
    }
  }

  return closest;
}

std::vector<Direction> AiController::find_path_to_target(Robot& target) {
  std::vector<Direction> path;
  if (bot == nullptr || !bot->is_alive() || gamefield == nullptr) {
    return path;
  }

  const GameField::Point start = bot->get_position();
  const GameField::Point target_pos = target.get_position();

  int range = (target.get_team() == bot->get_team() ? bot->get_repair_range() : bot->get_attack_range());
  if (GameField::get_distance(start, target_pos) <= range) {
    return path;
  }

  const int x_size = gamefield->get_x_size();
  const int y_size = gamefield->get_y_size();

  struct Steps {
    Direction dir;
    int dx;
    int dy;
  };

  const Steps moves[4] = {
    {Direction::left, -1, 0},
    {Direction::right, 1, 0},
    {Direction::up, 0, -1},
    {Direction::down, 0, 1}
  };

  std::vector<int> previous_move(x_size * y_size, -1);
  std::vector<bool> visited(x_size * y_size, false);
  std::queue<GameField::Point> q;

  q.push(start);
  visited[start.y * x_size + start.x] = true;

  GameField::Point end(-1, -1);
  bool found = false;

  while (!q.empty() && !found) {
    GameField::Point current = q.front();
    q.pop();

    for (int i = 0; i < 4; i++) {
      int nx = current.x + moves[i].dx;
      int ny = current.y + moves[i].dy;

      if (nx < 0 || nx >= x_size || ny < 0 || ny >= y_size) {
        continue;
      }

      int index = ny * x_size + nx;
      if (visited[index]) {
        continue;
      }
      visited[index] = true;

      GameField::Cell& cell = gamefield->get_cell(nx, ny);

      if (!cell.is_passable() || cell.is_occupied()) {
        continue;
      }

      previous_move[index] = i;

      if (GameField::get_distance(GameField::Point(nx, ny), target_pos) <= range) {
        end = GameField::Point(nx, ny);
        found = true;
        break;
      }

      q.push(GameField::Point(nx, ny));
    }
  }

  if (!found) {
    return path;
  }

  GameField::Point current = end;
  while (!(current.x == start.x && current.y == start.y)) {
    int move_index = previous_move[current.y * x_size + current.x];
    path.push_back(moves[move_index].dir);

    current.x -= moves[move_index].dx;
    current.y -= moves[move_index].dy;
  }

  return path;
}

std::optional<GameField::Point> AiController::find_teleport_point(GameField::Point goal, bool closer) {
  GameField::Point position = bot->get_position();
  int best_distance = GameField::get_distance(position, goal);
  std::optional<GameField::Point> best_point;

  for (int y = position.y - TELEPORT_RANGE; y <= position.y + TELEPORT_RANGE; y++) {
    for (int x = position.x - TELEPORT_RANGE; x <= position.x + TELEPORT_RANGE; x++) {
      if (x < 0 || x >= gamefield->get_x_size() || y < 0 || y >= gamefield->get_y_size()) {
        continue;
      }

      GameField::Point point(x, y);
      if (GameField::get_distance(position, point) > TELEPORT_RANGE) {
        continue;
      }

      GameField::Cell& cell = gamefield->get_cell(point);
      if (!cell.is_passable() || cell.is_occupied()) {
        continue;
      }

      int distance = GameField::get_distance(point, goal);
      if ((closer && distance < best_distance) || (!closer && distance > best_distance)) {
        best_distance = distance;
        best_point = point;
      }
    }
  }

  return best_point;
}

std::vector<CommandResult> AiController::move_along_path(std::vector<Direction>& path, int reserve_action_points) {
  std::vector<CommandResult> results;
  while (!path.empty() && reserve_action_points > 0) {
    CommandResult result = execute_move(path.back());
    results.push_back(result);

    if (result.failure != CommandResult::FailureReason::None) {
      break;
    }

    path.pop_back();
    reserve_action_points--;
  }
  return results;
}

CommandResult AiController::execute_move(Direction direction) {
  Command cmd(Command::Instruction::Move, {direction_to_string(direction)});
  return CommandExecutor::execute(bot, cmd);
}

CommandResult AiController::execute_attack(Robot& target) {
  GameField::Point point = target.get_position();
  Command cmd(Command::Instruction::Attack, {std::to_string(point.x), std::to_string(point.y)});
  return CommandExecutor::execute(bot, cmd);
}

CommandResult AiController::execute_repair(Robot& target) {
  GameField::Point point = target.get_position();
  Command cmd(Command::Instruction::Repair, {std::to_string(point.x), std::to_string(point.y)});
  return CommandExecutor::execute(bot, cmd);
}

CommandResult AiController::execute_repair_self() {
  Command cmd(Command::Instruction::Repair, {"self"});
  return CommandExecutor::execute(bot, cmd);
}

CommandResult AiController::execute_cast(std::string name) {
  Command command(Command::Instruction::Cast, {name});
  return CommandExecutor::execute(bot, command);
}

CommandResult AiController::execute_cast(std::string name, GameField::Point point) {
  Command command(Command::Instruction::Cast, {name, std::to_string(point.x), std::to_string(point.y)});
  return CommandExecutor::execute(bot, command);
}

std::vector<CommandResult> AiController::heal_with_ability(int health_threshold) {
  std::vector<CommandResult> results;
  if (!has_ability(HEAL_ABILITY_NAME)) {
    return results;
  }

  while (bot->is_alive() && bot->get_health() < health_threshold) {
    CommandResult result = execute_cast(HEAL_ABILITY_NAME);
    if (result.failure != CommandResult::FailureReason::None) {
      break;
    }
    results.push_back(result);
  }

  return results;
}

CommandResult AiController::teleport_to(GameField::Point goal, bool closer) {
  if (!has_ability(TELEPORT_ABILITY_NAME)) {
    return CommandResult(CommandResult::FailureReason::AbilityNotLearned, {});
  }

  std::optional<GameField::Point> point = find_teleport_point(goal, closer);
  if (!point.has_value()) {
    return CommandResult(CommandResult::FailureReason::OutOfRange, {});
  }

  return execute_cast(TELEPORT_ABILITY_NAME, *point);
}

Robot* AiController::approach_target(bool ally, std::vector<CommandResult>& results) {
  Robot* target = find_closest_target_to_move(ally);
  if (target == nullptr) {
    target = find_closest_target_on_field(ally);
  }
  if (target == nullptr) {
    return nullptr;
  }

  int range = (ally ? bot->get_repair_range() : bot->get_attack_range());
  int action_cost = (ally ? Robot::ACTION_POINTS_FOR_REPAIR : Robot::ACTION_POINTS_FOR_ATTACK);

  std::vector<Direction> path = find_path_to_target(*target);

  if (has_ability(TELEPORT_ABILITY_NAME)) {
    int action_points_reserved = bot->get_action_points_left() - action_cost;

    while (GameField::get_distance(bot->get_position(), target->get_position()) > range 
        && (path.empty() || static_cast<int>(path.size()) > action_points_reserved)) {
      CommandResult result = teleport_to(target->get_position(), true);
      if (result.failure != CommandResult::FailureReason::None) {
        break;
      }
      results.push_back(result);
      path = find_path_to_target(*target);
    }
  }

  auto move_results = move_along_path(path, bot->get_action_points_left());
  for (auto move_result : move_results){
    results.push_back(move_result);
  }
  return target;
}

std::vector<CommandResult> AiController::aggressive_turn() {
  std::vector<CommandResult> results;

  auto heal_results = heal_with_ability(bot->get_max_health() / 3);
  for (auto heal_result : heal_results){
    results.push_back(heal_result);
  }

  Robot* target = find_nearby_target_to_interact(false);
  if (target == nullptr) {
    target = approach_target(false, results);
  }

  if (target == nullptr) {
    return results;
  }

  while (target->is_alive()){
    CommandResult result = execute_attack(*target);
    if (result.failure != CommandResult::FailureReason::None) {
      break;
    }
    results.push_back(result);
  }

  return results;
}

std::vector<CommandResult> AiController::defensive_turn() {
  std::vector<CommandResult> results;

  auto heal_results = heal_with_ability(bot->get_max_health() / 2);
  for (auto heal_result : heal_results){
    results.push_back(heal_result);
  }

  Robot* danger = find_closest_target_on_field(false);
  if (danger != nullptr && bot->get_health() <= bot->get_max_health() / 3 &&
      GameField::get_distance(bot->get_position(), danger->get_position()) <= FLEE_DANGER_DISTANCE) {
    CommandResult result = teleport_to(danger->get_position(), false);
    if (result.failure == CommandResult::FailureReason::None) {
      results.push_back(result);
    }
  }

  if (bot->get_health() <= bot->get_max_health() / 3 && bot->get_action_points_left() >= Robot::ACTION_POINTS_FOR_SELF_REPAIR) {
    results.push_back(execute_repair_self());
  }

  Robot* target = find_nearby_target_to_interact(false);
  if (target != nullptr) {
    while (target->is_alive()){
      CommandResult result = execute_attack(*target);
      if (result.failure != CommandResult::FailureReason::None) {
        break;
      }
      results.push_back(result);
    }
    return results;
  }

  target = find_nearby_target_to_interact(true);
  if (target != nullptr && target->is_alive()) {
    while (target->is_alive()){
      CommandResult result = execute_repair(*target);
      if (result.failure != CommandResult::FailureReason::None) {
        break;
      }
      results.push_back(result);
    }
  } else {
    if (bot->get_action_points_left() >= Robot::ACTION_POINTS_FOR_SELF_REPAIR && bot->get_health() < bot->get_max_health()) {
      results.push_back(execute_repair_self());
    }
  }

  return results;
}

std::vector<CommandResult> AiController::supportive_turn() {
  std::vector<CommandResult> results;

  auto heal_results = heal_with_ability(bot->get_max_health() / 3);
  for (auto heal_result : heal_results){
    results.push_back(heal_result);
  }

  Robot* target = find_nearby_target_to_interact(true);
  if (target == nullptr) {
    target = approach_target(true, results);
  }

  if (target == nullptr) {
    behavior = Behavior::defensive;
    auto def_results = defensive_turn();
    for (auto def_result : def_results){
      results.push_back(def_result);
    }
    return results;
  }

  while (target->is_alive()){
    CommandResult result = execute_repair(*target);
    if (result.failure != CommandResult::FailureReason::None) {
      break;
    }
    results.push_back(result);
  }

  return results;
}

TurnResult AiController::make_turn() {
  std::vector<CommandResult> results;
  switch (behavior) {
    case Behavior::aggressive:
      results = aggressive_turn();
      break;
    case Behavior::defensive:
      results = defensive_turn();
      break;
    case Behavior::supportive:
      results = supportive_turn();
      break;
  }
  return TurnResult(Interrupt::OK, results);
}
