#pragma once

#include "DTO/Command.h"
#include "DTO/TurnResult.h"
#include "Models/Robot.h"

#include <string>
#include <unordered_map>

class TurnManager;
class Logger;
class GameField;

template <typename LevelGenerator>
class Game{
  public:
    enum class Status{
      Default, Victory, Defeat
    };

  private:
    struct PlayerSnapshot{
      int level = 1;
      int experience = 0;
      int health = Robot::BASE_HEALTH;
      int ability_points = Robot::START_ABILITY_POINTS;
      std::unordered_map<std::string, int> abilities;
    };

    Status status = Status::Default;
    int current_level = 1;

    LevelGenerator generator;
    Logger* logger = nullptr;
    GameField* gamefield = nullptr;
    TurnManager* turn_manager = nullptr;
    Robot* player_robot = nullptr;

    void cleanup_level();
    PlayerSnapshot capture_player_state() const;
    void apply_player_state(const PlayerSnapshot& snap);
    void load_level(int level, const PlayerSnapshot* carry_over = nullptr);

  public:
    explicit Game(Logger* logger = nullptr);
    Game(int level, GameField* field, TurnManager* turns, Robot* player, Logger* logger = nullptr);
    Game(LevelGenerator gen);
    ~Game();

    void restart();
    TurnResult step();

    void submit_command(Command command);
    Command pop_last_command();
    void resolve_interruption();

    // Getters
    Status get_status() const;
    int get_current_level() const;
    GameField* get_gamefield() const;
    Robot* get_player_robot() const;
    Robot* get_current_robot() const;
    TurnManager* get_turn_manager() const;

    void replace_state(int level, GameField* new_field, TurnManager* new_tm, Robot* new_player);
};
