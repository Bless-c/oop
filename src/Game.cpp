#include "include/Service/Logger.h"
#include "include/Game.h"
#include "include/Models/GameField.h"
#include "include/Models/Robot.h"
#include "include/Service/Controllers/Controller.h"
#include "include/Service/GameFieldGenerators/LevelGenerators/EndlessLevelGenerator.h"
#include "include/Service/GameFieldGenerators/LevelGenerators/FixedLevelGenerator.h"
#include "include/Service/GameFieldGenerators/LevelGenerators/RandomLevelGenerator.h"
#include "include/Service/TurnManager.h"

#include <algorithm>

template <typename LevelGenerator>
void Game<LevelGenerator>::cleanup_level(){
  delete turn_manager;
  turn_manager = nullptr;
  delete gamefield;
  gamefield = nullptr;
  player_robot = nullptr;
}

template <typename LevelGenerator>
typename Game<LevelGenerator>::PlayerSnapshot Game<LevelGenerator>::capture_player_state() const {
  PlayerSnapshot snap;
  if (player_robot != nullptr){
    snap.level = player_robot->get_level();
    snap.experience = player_robot->get_experience();
    snap.health = player_robot->get_health();
    snap.ability_points = player_robot->get_ability_points();
    snap.abilities = player_robot->get_abilities();
  }
  return snap;
}

template <typename LevelGenerator>
void Game<LevelGenerator>::apply_player_state(const PlayerSnapshot& snap){
  if (player_robot == nullptr){
    return;
  }
  player_robot->set_level(snap.level);
  player_robot->set_experience(snap.experience);
  player_robot->set_health(std::min(snap.health, player_robot->get_max_health()));
  player_robot->set_ability_points(snap.ability_points);
  player_robot->get_abilities() = snap.abilities;
  player_robot->set_energy(Robot::BASE_ENERGY);
}

template <typename LevelGenerator>
void Game<LevelGenerator>::load_level(int level, const PlayerSnapshot* carry_over){
  cleanup_level();
  current_level = level;
  turn_manager = new TurnManager();
  gamefield = generator.generate(current_level);

  for (auto controller : generator.get_controllers_on_field()){
    if (controller->get_robot()->get_id() == 0){
      player_robot = controller->get_robot();
    }
    turn_manager->register_controller(controller);
  }

  if (carry_over != nullptr){
    apply_player_state(*carry_over);
  }
}

template <typename LevelGenerator>
Game<LevelGenerator>::Game(Logger* logger) : logger(logger){
  load_level(1);
}

template <typename LevelGenerator>
Game<LevelGenerator>::Game(LevelGenerator gen) : generator(gen){
  load_level(1);
}

template <typename LevelGenerator>
Game<LevelGenerator>::~Game(){
  cleanup_level();
}

template <typename LevelGenerator>
void Game<LevelGenerator>::restart(){
  status = Status::Default;
  load_level(1);
}

template <typename LevelGenerator>
TurnResult Game<LevelGenerator>::step(){
  if (!turn_manager->can_make_turn()){
    return TurnResult(Interrupt::OK, {});
  }

  TurnResult result = turn_manager->turn();
  if (logger){
    log_turn(*logger, result);
  }

  if (result.interruption == Interrupt::VICTORY){
    if (generator.has_next_level(current_level)){
      PlayerSnapshot snap = capture_player_state();
      load_level(current_level + 1, &snap);
      if (logger){
        logger->log(LogLevel::GameInfo, "Entered level " + std::to_string(current_level));
      }
      return TurnResult(Interrupt::LEVEL_COMPLETE, {});
    } else {
      status = Status::Victory;
    }
  } else if (result.interruption == Interrupt::DEFEAT){
    status = Status::Defeat;
  }

  return result;
}

template <typename LevelGenerator>
void Game<LevelGenerator>::submit_command(Command command){
  turn_manager->input_command(command);
  turn_manager->resolve_interruption();
}

template <typename LevelGenerator>
Command Game<LevelGenerator>::pop_last_command(){
  return turn_manager->output_command();
}

template <typename LevelGenerator>
void Game<LevelGenerator>::resolve_interruption(){
  turn_manager->resolve_interruption();
}

template <typename LevelGenerator>
typename Game<LevelGenerator>::Status Game<LevelGenerator>::get_status() const {
  return status;
}

template <typename LevelGenerator>
int Game<LevelGenerator>::get_current_level() const {
  return current_level;
}

template <typename LevelGenerator>
GameField* Game<LevelGenerator>::get_gamefield() const {
  return gamefield;
}

template <typename LevelGenerator>
Robot* Game<LevelGenerator>::get_player_robot() const {
  return player_robot;
}

template <typename LevelGenerator>
Robot* Game<LevelGenerator>::get_current_robot() const {
  return turn_manager->get_current_robot();
}

template <typename LevelGenerator>
TurnManager* Game<LevelGenerator>::get_turn_manager() const {
  return turn_manager;
}

template <typename LevelGenerator>
void Game<LevelGenerator>::replace_state(int level, GameField* new_field, TurnManager* new_tm, Robot* new_player){
  cleanup_level();
  status = Status::Default;
  current_level = level;
  gamefield = new_field;
  turn_manager = new_tm;
  player_robot = new_player;
}

template <typename LevelGenerator>
Game<LevelGenerator>::Game(int level, GameField* field, TurnManager* turns, Robot* player, Logger* logger)
  : current_level(level), logger(logger), gamefield(field), turn_manager(turns), player_robot(player) {}

template class Game<FixedLevelGenerator>;
template class Game<EndlessLevelGenerator>;
template class Game<RandomLevelGenerator<3>>;
