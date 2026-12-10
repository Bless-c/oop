#pragma once

#include "Theme.h"
#include "../../DTO/CommandResult.h"
#include "../../Enums/PlayerStatus.h"

class Robot;

#include <string>

class OutputFormater{
  std::string_view player_color        = Theme::Preset::player_color;
  std::string_view ally_color          = Theme::Preset::ally_color;
  std::string_view enemy_color         = Theme::Preset::enemy_color;

  std::string_view fail_color          = Theme::Basic::RED;

  std::string_view damage_dealt_color  = Theme::Basic::RED;
  std::string_view damage_taken_color  = Theme::Basic::RED;

  std::string_view dead_unit_color     = Theme::Basic::RED;

  std::string_view heal_dealt_color    = Theme::Basic::GREEN;
  std::string_view heal_recieved_color = Theme::Basic::GREEN;

  std::string_view upgrade_color       = Theme::TrueColor::PURPLE;

  std::string_view ability_color       = Theme::Basic::YELLOW;
  std::string_view energy_color        = Theme::Basic::YELLOW;

  std::string format_bot_tag(Robot* bot);

  public:
    enum class RobotStatusType{
      Basic, Abilities, Effects, Full
    };

    void set_player_color(std::string_view color) { player_color = color; }
    void set_ally_color(std::string_view color) { ally_color = color; }
    void set_enemy_color(std::string_view color) { enemy_color = color; }
    void set_fail_color(std::string_view color) { fail_color = color; }
    void set_damage_dealt_color(std::string_view color) { damage_dealt_color = color; }
    void set_damage_taken_color(std::string_view color) { damage_taken_color = color; }
    void set_dead_unit_color(std::string_view color) { dead_unit_color = color; }
    void set_heal_dealt_color(std::string_view color) { heal_dealt_color = color; }
    void set_heal_recieved_color(std::string_view color) { heal_recieved_color = color; }
    void set_upgrade_color(std::string_view color) { upgrade_color = color; }

    std::string format_command_result(const CommandResult& result);
    std::string format_help();
    std::string format_robot_status(Robot* bot, RobotStatusType type);
    std::string format_scripts_catalog(Robot* bot);
    std::string format_input_prompt(PlayerStatus status, Robot* bot);
    std::string format_menu();
    std::string format_victory_message();
    std::string format_defeat_message();
};
