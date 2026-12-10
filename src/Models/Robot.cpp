#include "../include/Models/Robot.h"
#include "../include/Service/RobotDataManipulator.h"
#include "../include/Service/EffectStatuses/EffectStatus.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

int Robot::next_id(){
  if (ID_COUNTER > std::numeric_limits<int>::max()) throw std::overflow_error("No robot IDs left");
  return static_cast<int>(ID_COUNTER++);
}

Robot::Robot(GameField* gamefield, GameField::Point position, Team team, int saved_id)
    : id(saved_id), team(team) {
  if (gamefield == nullptr){
    throw std::invalid_argument("Cannot create robot at empty gamefield");
  }
  repair_power = static_cast<int>(std::round(REPAIR_POWER_LEVEL_SCALE_FACTOR * BASE_DAMAGE));
  this->gamefield = gamefield;
  set_position(position);
  spawned = true;

}

Robot::Robot(GameField* gamefield, GameField::Point position)
    : Robot(gamefield, position, Team::Enemies) {}

Robot::Robot(GameField* gamefield, GameField::Point position, Team team)
    : Robot(gamefield, position, team, next_id()) {}

Robot::~Robot(){
  if (spawned){
    detach();
  }
  if (manipulator != nullptr){
    delete manipulator;
  }
  for (auto status : effect_statuses){
    delete status;
  }
}

int Robot::get_experience_for_next_level() const {
  return static_cast<int>(std::round(XP_LEVEL_SCALE_FACTOR * std::pow(level, XP_LEVEL_SCALE_EXPONENT)));
}

int Robot::get_experience_for_attack() const {
  return static_cast<int>(std::round(XP_PER_DAMAGE_RATIO * attack_damage));
}

int Robot::get_experience_for_kill(Robot& target) const {
  return static_cast<int>(std::round(XP_FOR_KILL_FACTOR * std::pow(target.get_level(), 2) / level));
}

bool Robot::can_level_up() const {
  return experience >= get_experience_for_next_level() && action_points_left == action_points;
}

void Robot::set_max_health(int value){
  if (value <= 0) {
    throw std::invalid_argument("Max health value should be greater than 0");
  }
  max_health = value;
}

void Robot::set_health(int value){
  if (value > max_health) {
    throw std::invalid_argument("Health value couldn't be greater than max health");
  } else if (value < 0) {
    throw std::invalid_argument("Health value couldn't be lower than 0");
  } else if (value == 0){
    detach();
  }
  health = value;
}

void Robot::set_max_energy(int value){
  if (value <= 0) {
    throw std::invalid_argument("Max energy value should be greater than 0");
  }
  max_energy = value;
}

void Robot::set_energy(int value){
  if (value > max_energy) {
    throw std::invalid_argument("Energy value couldn't be greater than max energy");
  } else if (value < 0) {
    throw std::invalid_argument("Energy value couldn't be lower than 0");
  }
  energy = value;
}

void Robot::set_attack_damage(int value){
  if (value < 0) {
    throw std::invalid_argument("Attack damage couldn't be lower than 0");
  }
  attack_damage = value;
}

void Robot::set_attack_range(int value){
  if (value < 0) {
    throw std::invalid_argument("Attack range couldn't be lower than 0");
  } else if (value > MAX_ATTACK_RANGE) {
    throw std::invalid_argument("Attack range couldn't be higher than MAX_ATTACK_RANGE");
  }
  attack_range = value;
}

void Robot::set_repair_power(int value){
  if (value < 0) {
    throw std::invalid_argument("Repair power couldn't be lower than 0");
  }
  repair_power = value;
}

void Robot::set_experience(int value){
  if (value < 0){
    throw std::invalid_argument("Experience value couldn't be lower than 0");
  }
  experience = value;
}

void Robot::set_level(int value){
  if (value < 0){
    throw std::invalid_argument("Level value couldn't be lower than 0");
  }

  attack_damage = BASE_DAMAGE + static_cast<int>(std::round(DAMAGE_LEVEL_SCALE_FACTOR * std::pow(value, DAMAGE_LEVEL_SCALE_EXPONENT)));
  repair_power = static_cast<int>(std::round(REPAIR_POWER_LEVEL_SCALE_FACTOR * attack_damage));
  max_health = static_cast<int>(std::round(HEALTH_LEVEL_SCALE_FACTOR * attack_damage));
  level = value;
}

void Robot::set_action_points(int value){
  if (value < MIN_ACTION_POINTS){
    throw std::invalid_argument("Action points value should be greater than MIN_ACTION_POINTS");
  }
  action_points = value;
}

void Robot::set_action_points_left(int value){
  if (value < 0){
    throw std::invalid_argument("Action points left value should be greater than 0");
  } else if (value > action_points){
    throw std::invalid_argument("Action points left value should be lower than action points");
  }
  action_points_left = value;
}

void Robot::set_ability_points(int value){
  if (value < 0){
    throw std::invalid_argument("Ability points value should be greater than 0");
  }
  
  ability_points = value;
}

void Robot::set_team(Team team) {
  this->team = team;
}

void Robot::set_position(GameField::Point position){
  if (position.x >= gamefield->get_x_size() || position.x < 0 || position.y >= gamefield->get_y_size() || position.y < 0){
    throw std::out_of_range("Position coordinates is out of range of gamefield sizes");
  }

  GameField::Cell& cell = gamefield->get_cell(position);
  if (cell.is_occupied()){
    throw std::logic_error("Cell is already occupied");
  } else if (!cell.is_passable()){
    throw std::logic_error("Cell is impassable");
  }
  
  if (spawned){
    GameField::Cell& old_cell = gamefield->get_cell(this->position);
    old_cell.remove_robot();
  }
  this->position = position;
  cell.place_robot(this);
}

void Robot::prepare_for_next_turn(){
  set_energy(std::min(max_energy, energy + ENERGY_REGEN_PER_TURN));
  action_points_left = action_points;
}

void Robot::detach(){
  if (spawned){
    gamefield->get_cell(position).remove_robot();
  }
  spawned = false;
}

RobotDataManipulator* Robot::get_data_manipulator(){
  if (manipulator == nullptr){
    manipulator = new RobotDataManipulator(this);
  }
  return manipulator;
}
