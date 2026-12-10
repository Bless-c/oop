#pragma once

#include "../Enums/Team.h"
#include "GameField.h"

class RobotDataManipulator;
class EffectStatus;

#include <vector>
#include <unordered_map>

class Robot{
  friend class SaveManager;
  // XP(L) = round(XP_LEVEL_SCALE_FACTOR * level ^ XP_LEVEL_SCALE_EXPONENT)
  static constexpr double XP_LEVEL_SCALE_EXPONENT = 1.5;
  static constexpr double XP_LEVEL_SCALE_FACTOR = 100.0;

  // Damage(L) = round(BASE_DAMAGE + DAMAGE_LEVEL_SCALE_FACTOR * LEVEL ^ DAMAGE_LEVEL_SCALE_EXPONENT)
  static constexpr double DAMAGE_LEVEL_SCALE_FACTOR = 4.25;
  static constexpr double DAMAGE_LEVEL_SCALE_EXPONENT = 1.3;

  // Repair_power(L) = round(REPAIR_POWER_LEVEL_SCALE_FACTOR * Damage(L))
  static constexpr double REPAIR_POWER_LEVEL_SCALE_FACTOR = 1.2;

  // Health(L) = HEALTH_LEVEL_SCALE_FACTOR * Damage(L)
  static constexpr double HEALTH_LEVEL_SCALE_FACTOR = 5.0;

  int id; // 0 for player
  static inline long long ID_COUNTER = 1;
  static int next_id();
  Robot(GameField* field, GameField::Point pos, Team team, int saved_id);

  Team team = Team::Enemies;

  int max_health = BASE_HEALTH;
  int health = BASE_HEALTH;

  int max_energy = BASE_ENERGY;
  int energy = BASE_ENERGY;

  int attack_damage = BASE_DAMAGE;
  int attack_range = BASE_ATTACK_RANGE;

  int repair_power;
  int repair_range = BASE_REPAIR_RANGE;

  int level = 1;
  int experience = 0;

  int action_points = BASE_ACTION_POINTS;
  int action_points_left = action_points;

  int ability_points = START_ABILITY_POINTS;

  std::unordered_map<std::string, int> abilities;
  std::vector<EffectStatus*> effect_statuses;

  GameField* gamefield;
  GameField::Point position;
  bool spawned = false;

  RobotDataManipulator* manipulator = nullptr;

  public:
    static constexpr int BASE_HEALTH = 100;
    static constexpr int BASE_ENERGY = 50;
    static constexpr int ENERGY_REGEN_PER_TURN = 10;

    static constexpr int BASE_DAMAGE = 22;
    static constexpr int BASE_REPAIR_POWER = BASE_DAMAGE * 1.2;

    static constexpr int BASE_ATTACK_RANGE = 1;
    static constexpr int MAX_ATTACK_RANGE = 5;

    static constexpr int BASE_REPAIR_RANGE = 1;
    static constexpr double REPAIR_SELF_SCALE_FACTOR = 0.3;

    static constexpr int MIN_ACTION_POINTS = 3;
    static constexpr int BASE_ACTION_POINTS = 4;

    static constexpr int START_ABILITY_POINTS = 1;

    static constexpr double XP_PER_DAMAGE_RATIO = 0.5;

    // xp = round(XP_FOR_KILL_FACTOR * (L_target) ^ 2 / L_attacker)
    static constexpr double XP_FOR_KILL_FACTOR = 40.0;

    static constexpr int ACTION_POINTS_FOR_ATTACK = 2;
    static constexpr int ACTION_POINTS_FOR_REPAIR = 2;
    static constexpr int ACTION_POINTS_FOR_SELF_REPAIR = 2;
    // for level-up using max action_points;
    
  public:
    Robot(GameField* gamefield, GameField::Point position);
    Robot(GameField* gamefield, GameField::Point position, Team team);
    ~Robot();

    // Getters
    int get_id() const { return id; }

    bool is_alive() const { return health > 0 && spawned; }
    int get_max_health() const { return max_health; }
    int get_health() const { return health; }
    int get_max_energy() const { return max_energy; }
    int get_energy() const { return energy; }

    int get_attack_damage() const { return attack_damage; }
    int get_attack_range() const { return attack_range; }
    int get_repair_power() const { return repair_power; }
    int get_repair_range() const { return repair_range; }

    int get_experience() const { return experience; }
    int get_experience_for_next_level() const;
    int get_experience_for_attack() const;
    int get_experience_for_kill(Robot& target) const;

    int get_level() const { return level; }
    bool can_level_up() const;
    int get_action_points() const { return action_points; }
    int get_action_points_left() const { return action_points_left; }
    int get_ability_points() const { return ability_points; }

    Team get_team() const { return team; }
    GameField* get_gamefield() const { return gamefield; }
    GameField::Point get_position() const { return position; }
    bool is_detached() const { return !spawned; }

    // Setters
    void set_max_health(int value);
    void set_health(int value);
    void set_max_energy(int value);
    void set_energy(int value);

    void set_attack_damage(int value);
    void set_attack_range(int value);
    void set_repair_power(int value);

    void set_experience(int value);
    void set_level(int value);

    void set_action_points(int value);
    void set_action_points_left(int value);
    void set_ability_points(int value);

    void set_team(Team team);
    void set_position(GameField::Point position);

    // Logic methods
    void prepare_for_next_turn();
    void detach();
    void become_player_robot() { id = 0; }

    // DataManipulations:
    RobotDataManipulator* get_data_manipulator();
    std::unordered_map<std::string, int>& get_abilities() { return abilities; }
    std::vector<EffectStatus*>& get_effect_statuses() { return effect_statuses; }
};
