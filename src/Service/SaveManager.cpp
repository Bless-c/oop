#include <algorithm>
#include "../include/Service/SaveManager.h"
#include "../include/Service/GameFieldGenerators/LevelGenerators/FixedLevelGenerator.h"
#include "../include/Service/RobotAbilityCaster.h"
#include <fstream>
#include <filesystem>
#include <limits>
#include <cstdlib>
#include <unistd.h>

namespace {
constexpr char path[] = "game.sav";
void check(bool valid, const char* message) {
  if (!valid) throw std::runtime_error(message);
}
template<typename T>
T read(std::istream& in) {
  T value;
  check(bool(in >> value), "Incomplete or invalid save");
  return value;
}
int number(std::istream& in, int low, int high = std::numeric_limits<int>::max()) {
  int value = read<int>(in);
  check(value >= low && value <= high, "Save value outside allowed range");
  return value;
}
void write_effects(std::ostream& out, const std::vector<EffectStatus*>& effects) {
  out << effects.size();
  for (auto* effect : effects) {
    std::string type;
    if (dynamic_cast<Shield*>(effect)) type = "shield";
    else if (dynamic_cast<Overheat*>(effect)) type = "overheat";
    else if (dynamic_cast<Overload*>(effect)) type = "overload";
    else if (dynamic_cast<Slowed*>(effect)) type = "slowed";
    else throw std::logic_error("Unknown effect");
    out << ' ' << type << ' ' << effect->left();
  }
  out << '\n';
}
EffectStatus* read_effect(std::istream& in) {
  auto type = read<std::string>(in);
  int value = number(in, 1);
  if (type == "shield") return new Shield(value);
  if (type == "slowed") return new Slowed(value);
  if (type == "overheat") return new Overheat(value);
  if (type == "overload") return new Overload(value);
  throw std::runtime_error("Unknown effect in save");
}
}

SavedSession::~SavedSession(){
  delete turns;
  delete field;
}

void SaveManager::save(const std::string& mode, int level, GameField& field, const TurnManager& turns) {
  char temp[] = "game.sav.XXXXXX";
  int fd = mkstemp(temp);
  check(fd >= 0, "Cannot create save file");
  close(fd);
  try {
    std::ofstream out(temp);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out << "ROBOTS 1 " << mode << ' ' << level << '\n'
        << field.get_x_size() << ' ' << field.get_y_size() << '\n';
    for (int y = 0; y < field.get_y_size(); ++y) {
      for (int x = 0; x < field.get_x_size(); ++x)
        out << (field.get_cell(x,y).is_passable() ? '.' : '#');
      out << '\n';
    }
    for (int y = 0; y < field.get_y_size(); ++y)
      for (int x = 0; x < field.get_x_size(); ++x)
        write_effects(out, field.get_cell(x,y).get_statuses());

    std::vector<Controller*> alive;
    for (auto* c : turns.get_turn_queue())
      if (c->is_robot_alive()) alive.push_back(c);
    out << alive.size() << '\n';
    for (auto* c : alive) {
      Robot& r = *c->get_robot();
      auto* ai = dynamic_cast<AiController*>(c);
      out << r.id << ' ' << int(r.team) << ' ' << (ai ? int(ai->get_behavior()) : -1)
          << ' ' << r.position.x << ' ' << r.position.y << '\n'
          << r.level << ' ' << r.experience << ' ' << r.max_health << ' ' << r.health
          << ' ' << r.max_energy << ' ' << r.energy << ' ' << r.attack_damage << ' ' << r.attack_range
          << ' ' << r.repair_power << ' ' << r.action_points << ' ' << r.action_points_left
          << ' ' << r.ability_points << '\n' << r.abilities.size() << '\n';
      for (const auto& [name, rank] : r.abilities) out << name << ' ' << rank << '\n';
      write_effects(out, r.effect_statuses);
    }
    out << "END\n";
    out.close();
    std::filesystem::rename(temp, path);
  } catch (...) {
    std::remove(temp);
    throw;
  }
}

void SaveManager::load(SavedSession& saved){
  std::ifstream in(path);
  check(in.is_open(), "Cannot open game.sav");
  check(read<std::string>(in) == "ROBOTS" && read<int>(in) == 1, "Unknown save format");
  SavedSession s;
  s.mode = read<std::string>(in);
  s.level = number(in, 1);
  check(s.mode == "fixed" || s.mode == "random" || s.mode == "endless", "Invalid mode");
  if (s.mode == "fixed") check(FixedLevelGenerator().has_next_level(s.level-1), "Invalid fixed level");
  if (s.mode == "random") check(s.level <= 3, "Invalid random level");
  int w = number(in, GameField::MIN_SIDE_SIZE, GameField::MAX_SIDE_SIZE);
  int h = number(in, GameField::MIN_SIDE_SIZE, GameField::MAX_SIDE_SIZE);
  std::vector<bool> passable;
  for (int y = 0; y < h; ++y) {
    auto row = read<std::string>(in);
    check(row.size() == size_t(w), "Invalid row width");
    for (char tile : row) {
      check(tile == '.' || tile == '#', "Invalid tile");
      passable.push_back(tile == '.');
    }
  }
  s.field = new GameField(w,h,passable);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      auto& cell = s.field->get_cell(x,y);
      int count = number(in, 0, cell.is_passable() ? 2 : 0);
      while (count--) {
        auto effect = read_effect(in);
        try{
          cell.add_status(effect);
        } catch (...){
          delete effect;
          throw;
        }
      }
    }

  s.turns = new TurnManager();
  std::unordered_set<int> ids;
  bool has_enemy = false;
  int count = number(in, 1, w*h);
  for (int i = 0; i < count; ++i) {
    int id = number(in, 0);
    auto team = Team(number(in, 0, 1));
    int behavior = number(in, -1, 2);
    check(ids.insert(id).second, "Duplicate robot ID");
    check((id == 0) == (i == 0) && (behavior == -1) == (id == 0), "Invalid player turn");
    check(id != 0 || team == Team::Allies, "Invalid player team");
    has_enemy |= team == Team::Enemies;
    GameField::Point pos{number(in,0,w-1), number(in,0,h-1)};
    Robot* robot = new Robot(s.field, pos, team, id);
    Controller* controller = nullptr;
    try{
      robot->level = number(in,1);
      robot->set_experience(number(in,0));
      robot->set_max_health(number(in,1));
      robot->set_health(number(in,1,robot->max_health));
      robot->set_max_energy(number(in,1));
      robot->set_energy(number(in,0,robot->max_energy));
      robot->set_attack_damage(number(in,0));
      robot->set_attack_range(number(in,0,Robot::MAX_ATTACK_RANGE));
      robot->set_repair_power(number(in,0));
      robot->set_action_points(number(in,Robot::MIN_ACTION_POINTS));
      robot->set_action_points_left(number(in,0,robot->action_points));
      robot->set_ability_points(number(in,0));
      int skills = number(in,0,RobotAbilityCaster::get_abilities_names().size());
      while (skills--) {
        auto name = read<std::string>(in);
        check(RobotAbilityCaster::find_ability_by_name(name) != nullptr, "Unknown ability");
        check(robot->abilities.emplace(name,number(in,1)).second, "Duplicate ability");
      }
      int effects = number(in,0,4);
      std::unordered_set<WorldMutation::Event> types;
      while (effects--) {
        auto e = read_effect(in);
        try{
          check(types.insert(e->event_on_creation()).second, "Duplicate robot effect");
          robot->effect_statuses.push_back(e);
        } catch (...){
          delete e;
          throw;
        }
      }
      if (id == 0){
        controller = new PlayerController(robot);
      } else {
        controller = new AiController(robot, AiController::Behavior(behavior));
      }
      s.turns->register_controller(controller);
    } catch (...){
      delete controller;
      delete robot;
      throw;
    }
    if (id == 0){
      s.player = robot;
    }
  }
  check(has_enemy && read<std::string>(in) == "END", "Incomplete session");
  in >> std::ws;
  check(in.eof(), "Unexpected trailing data");
  Robot::ID_COUNTER = std::max(Robot::ID_COUNTER, 1LL + *std::max_element(ids.begin(),ids.end()));
  saved.mode.swap(s.mode);
  delete saved.turns;
  delete saved.field;
  saved.level = s.level;
  saved.field = s.field;
  saved.turns = s.turns;
  saved.player = s.player;
  s.turns = nullptr;
  s.field = nullptr;
}
