#include "../include/Models/GameField.h"
#include "../include/Models/Robot.h"
#include "../include/Enums/Team.h"
#include "../include/Service/EffectStatuses/EffectStatus.h"

#include <stdexcept>
#include <cstdlib>
#include <random>

// Cell Constructors
GameField::Cell::Cell() : passable(true) {}

GameField::Cell::Cell(bool passable) : passable(passable) {}

GameField::Cell::~Cell() {
  for (auto status : statuses){
    delete status;
  }
}

void GameField::Cell::place_robot(Robot* robot) {
  if (robot == nullptr){
    throw std::invalid_argument("Robot pointer shouldn't be null");
  }
  if (!passable){
    throw std::logic_error("Cannot place robot on impassable cell");
  }
  if (is_occupied()){
    throw std::logic_error("Cannot place robot on occupied cell");
  }
  this->robot = robot;
}

void GameField::Cell::remove_robot() {
  robot = nullptr;
}

void GameField::Cell::add_status(EffectStatus* status){
  if (!passable){
    throw std::logic_error("Cannot place effect on impassable cell");
  }
  if (statuses.size() + 1 > MAX_STATUS_EFFECTS_ON_CELL){
    throw std::overflow_error("Amount of effects on cell is over MAX_STATUS_EFFECTS_ON_CELL");
  }
  statuses.push_back(status);
}

void GameField::Cell::remove_random_status(){
  if (statuses.empty()){
    return;
  }
  static std::random_device rd;
  static std::mt19937 gen(rd());

  std::uniform_int_distribution<std::size_t> dist(0, statuses.size() - 1);
  auto index = dist(gen);

  delete statuses[index];
  statuses.erase(statuses.begin() + index);
}

// GameField Constructors
GameField::GameField(int x_side_size, int y_side_size, const std::vector<bool>& initField) :
 x_side_size(x_side_size), y_side_size(y_side_size) {
  if (x_side_size < MIN_SIDE_SIZE || x_side_size > MAX_SIDE_SIZE) {
    throw std::invalid_argument("x side size is lower than MIN_SIDE_SIZE or higher than MAX_SIDE_SIZE");
  } else if (y_side_size < MIN_SIDE_SIZE || y_side_size > MAX_SIDE_SIZE){
    throw std::invalid_argument("y side size is lower than MIN_SIDE_SIZE or higher than MAX_SIDE_SIZE");
  }
  if (!initField.empty() && initField.size() != x_side_size * y_side_size){
    throw std::invalid_argument("initField does not match size");
  }

  field.reserve(x_side_size * y_side_size);

  if (initField.empty()){
    for (size_t i = 0; i < x_side_size * y_side_size; i++){
      field.emplace_back();
    }
  } else {
    for (size_t i = 0; i < x_side_size * y_side_size; i++){
      field.emplace_back(initField[i]);
    }
  }
}

GameField::GameField(int x_side_size, int y_side_size) : GameField(x_side_size, y_side_size, {}) {}

// Getters 
GameField::Cell& GameField::get_cell(int x, int y) {
  if (x >= x_side_size || x < 0){
    throw std::invalid_argument("x is out of range");
  }
  if (y >= y_side_size || y < 0){
    throw std::invalid_argument("y is out of range");
  }

  return field[y * x_side_size + x];
}

GameField::Cell& GameField::get_cell(const Point point) {
  return get_cell(point.x, point.y);
}

int GameField::get_distance(const Point& point1, const Point& point2){
  return std::abs(point1.x - point2.x) + std::abs(point1.y - point2.y);
}
