#include "../include/Service/TurnManager.h"
#include "../include/Service/EffectStatusApplier.h"

#include <stdexcept>

void TurnManager::cleanup_dead_robots(){
  auto it = turn_queue.begin();
  while (it != turn_queue.end()){
    Controller* controller = *it;

    if (controller == player_controller && !player_controller->is_robot_alive()){
      delete controller;
      player_controller = nullptr;
      it = turn_queue.erase(it);
      continue;
    }

    if (controller == nullptr){
      it = turn_queue.erase(it);
    } else if (!controller->is_robot_alive()){
      delete controller;
      it = turn_queue.erase(it);
    } else {
      it++;
    }
  }
}

bool TurnManager::is_queue_have_enemies(){
  auto it = turn_queue.begin();
  while (it != turn_queue.end()){
    Controller* controller = *it;

    if (controller != nullptr && controller->is_robot_alive() && controller->get_robot()->get_team() == Team::Enemies){
      return true;
    }
    it++;
  }
  return false;
}

TurnManager::~TurnManager(){
  std::unordered_set<Controller*> deleted;
  while (!turn_queue.empty()){
    Controller* controller = turn_queue.front();
    turn_queue.pop_front();
    if (controller != nullptr && deleted.find(controller) == deleted.end()){
      deleted.insert(controller);
      delete controller;
    }
  }

  for (auto robot : registered_robots){
    delete robot;
  }
}

void TurnManager::register_controller(Controller* controller) {
  auto* player = dynamic_cast<PlayerController*>(controller);
  if (player && player_controller) throw std::logic_error("Cannot register 2 players");
  turn_queue.push_back(controller);
  try {
    registered_robots.push_back(controller->get_robot());
  } catch (...) {
    turn_queue.pop_back();
    throw;
  }
  if (player) player_controller = player;
}

void TurnManager::input_command(Command command){
  if (player_controller == nullptr || !player_controller->is_robot_alive()){
    throw std::logic_error("Player is not in game");
  }
  player_controller->input_command(command);
}

Command TurnManager::output_command() {
  return player_controller->output_command();
}

bool TurnManager::can_make_turn(){
  return !interrupted && turn_queue.size() >= 1;
}

TurnResult TurnManager::turn(){
  TurnResult turn_result;

  if (player_controller == nullptr || !player_controller->is_robot_alive()){
    interrupted = true;
    turn_result.interruption = Interrupt::DEFEAT;
    return turn_result;
  }

  if (!is_queue_have_enemies()){
    interrupted = true;
    turn_result.interruption = Interrupt::VICTORY;
    return turn_result;
  }

  if (turn_queue.empty()){
    interrupted = true;
    turn_result.interruption = Interrupt::DEFEAT;
    return turn_result;
  }

  Controller* controller = turn_queue.front();
  if (controller->is_robot_alive()){
    turn_result = controller->make_turn();
    turn_result.bot = controller->get_robot();
    if (turn_result.interruption != Interrupt::OK){
      interrupted = true;
      return turn_result;
    }
    turn_result.results.push_back(EffectStatusApplier::apply_end_of_turn(controller->get_robot()));
    if (controller->is_robot_alive()){
      controller->prepare_for_next_turn();
      turn_queue.push_back(controller);
    }
  } else {
    turn_queue.pop_front();
    player_controller->output_command();
    delete controller;
    return turn_result;
  }

  if (player_controller == nullptr || !player_controller->is_robot_alive()){
    interrupted = true;
    turn_result.interruption = Interrupt::DEFEAT;
    return turn_result;
  } else if (player_controller != nullptr && player_controller->is_robot_alive() && !is_queue_have_enemies()){
    interrupted = true;
    turn_result.interruption = Interrupt::VICTORY;
    return turn_result;
  }

  player_controller->output_command();
  turn_queue.pop_front();
  cleanup_dead_robots();
  return turn_result;
}
