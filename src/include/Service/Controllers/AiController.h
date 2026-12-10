#pragma once

#include "Controller.h"
#include "../../Enums/Direction.h"
#include "../../Service/RobotAbilities/PhaseShift.h"
#include "../../Service/RobotAbilities/Reboot.h"

#include <optional>
#include <string>
#include <vector>

class AiController : public Controller {
  public:
    inline static const std::string HEAL_ABILITY_NAME = "reboot.sh";
    inline static const std::string TELEPORT_ABILITY_NAME = "phase_shift.sh";

    enum class Behavior{
      aggressive, defensive, supportive
    };
  
  private:
    static constexpr int TELEPORT_RANGE = PhaseShift::RANGE;
    static constexpr int FLEE_DANGER_DISTANCE = 3;

    std::string direction_to_string(Direction direction);

    Behavior behavior = Behavior::aggressive;

    bool has_ability(std::string name);

    Robot* find_nearby_target_to_interact(bool ally);
    Robot* find_closest_target_to_move(bool ally);
    Robot* find_closest_target_on_field(bool ally);
    std::vector<Direction> find_path_to_target(Robot& target);
    std::optional<GameField::Point> find_teleport_point(GameField::Point goal, bool closer);
    std::vector<CommandResult> move_along_path(std::vector<Direction>& path, int reserve_action_points);

    CommandResult execute_move(Direction direction);
    CommandResult execute_attack(Robot& robot);
    CommandResult execute_repair(Robot& robot);
    CommandResult execute_repair_self();
    CommandResult execute_cast(std::string name);
    CommandResult execute_cast(std::string name, GameField::Point point);

    std::vector<CommandResult> heal_with_ability(int health_threshold);
    CommandResult teleport_to(GameField::Point goal, bool closer);
    Robot* approach_target(bool ally, std::vector<CommandResult>& results);

    std::vector<CommandResult> aggressive_turn();
    std::vector<CommandResult> defensive_turn();
    std::vector<CommandResult> supportive_turn();

  public:
    AiController(Robot* robot);
    AiController(Robot* robot, Behavior behavior);

    void set_behavior(Behavior behavior);

    Behavior get_behavior() { return behavior; }

    TurnResult make_turn() override;
};
