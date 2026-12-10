#include "../../include/IO/ViewFormers/OutputFormater.h"
#include "../../include/Models/Robot.h"
#include "../../include/Service/RobotAbilityCaster.h"
#include "../../include/Service/EffectStatuses/EffectStatus.h"
#include "../../include/Service/EffectStatuses/Shield.h"
#include "../../include/Service/EffectStatuses/Overheat.h"
#include "../../include/Service/EffectStatuses/Slowed.h"
#include "../../include/Service/EffectStatuses/Overload.h"

#include <sstream>

std::string OutputFormater::format_bot_tag(Robot* bot) {
  if (bot == nullptr) {
    return "[UNKNOWN]";
  }

  std::string tag = (bot->get_team() == Team::Allies ? "ALLY#" : "ENEMY#");
  if (bot->get_id() == 0) {
    tag = "Player#";
  }
  tag += std::to_string(bot->get_level());

  std::string_view color = (bot->get_team() == Team::Allies ? ally_color : enemy_color);
  if (bot->get_id() == 0){
    color = player_color;
  }
  return std::string(color) + "[" + tag + "]" + std::string(Theme::RESET);
}

std::string OutputFormater::format_command_result(const CommandResult& result) {
  std::stringstream ss;

  if (result.failure != CommandResult::FailureReason::None) {
    ss << fail_color << "[FAIL] " << Theme::RESET;
    switch (result.failure) {
      case CommandResult::FailureReason::NotEnoughArguments:
        ss << "Missing arguments. Type 'help' for ISA.\n";
        break;
      case CommandResult::FailureReason::WrongArguments:
        ss << "Invalid arguments for command. Type 'help' for ISA.\n";
        break;
      case CommandResult::FailureReason::APLeft:
        ss << "Action points left. Cannot end turn\n";
        break;
      case CommandResult::FailureReason::NotEnoughAP:
        ss << "Not enough AP for action.\n";
        break;
      case CommandResult::FailureReason::NotEnoughAbilityPoints:
        ss << "Not enough SP to install script\n";
        break;
      case CommandResult::FailureReason::NotEnoughEnergy:
        ss << "Not enough energy to run script\n";
        break;
      case CommandResult::FailureReason::NotEnoughExperience:
        ss << "Memory core: Not enough experience to upgrade firmware.\n";
        break;
      case CommandResult::FailureReason::OutOfRange:
        ss << "Target coordinates are out of operational range.\n";
        break;
      case CommandResult::FailureReason::EmptyCell:
        ss << "Target sector is empty.\n";
        break;
      case CommandResult::FailureReason::TargetDead:
        ss << "Target unit is already dead.\n";
        break;
      case CommandResult::FailureReason::ImpassableCell:
        ss << "Collision: Sector is impassable terrain (#).\n";
        break;
      case CommandResult::FailureReason::AlreadyOccupied:
        ss << "Collision: Sector is occupied by another robot.\n";
        break;
      case CommandResult::FailureReason::AbilityNotFound:
        ss << "Script is missing\n";
        break;
      case CommandResult::FailureReason::AbilityNotLearned:
        ss << "Script is not installed\n";
        break;
      case CommandResult::FailureReason::AbilityAlreadyLearned:
        ss << "Script is already installed\n";
        break;
      case CommandResult::FailureReason::Slowed:
        ss << "Movement locked: Unit is SLOWED.\n";
        break;
      case CommandResult::FailureReason::Overloaded:
        ss << "Ability aborted (energy consumed): Unit was OVERLOADED (status cleared).\n";
        break;
      default:
        ss << "Command rejected by system.\n";
        break;
    }
    return ss.str();
  }

  for (const auto& mutation : result.mutations) {
    std::string bot_tag = format_bot_tag(mutation.bot);

    switch (mutation.event) {
      case WorldMutation::Event::Moved:
        ss << bot_tag << " Relocated to (" << mutation.point.x << ", " << mutation.point.y << ")"
           << Theme::DIM << " [-1AP]" << Theme::RESET << "\n";
        break;

      case WorldMutation::Event::Attacked:
        ss << bot_tag << " Fired at sector (" << mutation.point.x << ", " << mutation.point.y << ") "
           << "dealing " << damage_dealt_color << mutation.value << " DMG" << Theme::RESET << "\n";
        break;

      case WorldMutation::Event::DamageTaken:
        ss << "  -> " << bot_tag << " Integrity compromised: -" << damage_taken_color << mutation.value << " HP" << Theme::RESET
           << " | Current: " << mutation.bot->get_health() << "/" << mutation.bot->get_max_health() << "\n";
        break;

      case WorldMutation::Event::Died:
        ss << "  -> " << bot_tag << dead_unit_color << " [CRITICAL FAILURE: UNIT DESTROYED]" << Theme::RESET << "\n";
        break;

      case WorldMutation::Event::Repaired:
        ss << bot_tag << " Restored target systems at ("
           << mutation.point.x << ", " << mutation.point.y << "): +"
           << heal_dealt_color << mutation.value << " HP" << Theme::RESET << "\n";
        break;

      case WorldMutation::Event::RepairedSelf:
        ss << bot_tag << " Self-repair protocol finished: +"
           << heal_dealt_color << mutation.value << " HP" << Theme::RESET
           << " | Current: " << mutation.bot->get_health() << "/" << mutation.bot->get_max_health() << "\n";
        break;

      case WorldMutation::Event::Upgraded:
        ss << bot_tag << upgrade_color
           << " [FIRMWARE UPGRADED]" << Theme::RESET
           << " Rank ascended to " << Theme::BOLD << "Lv." << mutation.value << Theme::RESET
           << " | AP refactored." << "\n";
        break;

      case WorldMutation::Event::HealthRestored:
        ss << "  -> " << bot_tag << " Systems patched: +"
           << heal_recieved_color << mutation.value << " HP" << Theme::RESET << "\n";
        break;

      case WorldMutation::Event::DamageBlockedByShield:
        ss << "  -> " << bot_tag << " Shield absorbed " << -mutation.value << " DMG\n";
        break;
    
      case WorldMutation::Event::OverheatDamageTaken:
        ss << "  -> " << bot_tag << " Burning (Overheat): " << damage_taken_color << mutation.value << " DMG" << Theme::RESET << "\n";
        break;

      case WorldMutation::Event::AddedStatusSlowed:
        ss << "  -> " << bot_tag << " Status applied: [SLOWED] (" << mutation.value << " turns)\n";
        break;

      case WorldMutation::Event::AddedStatusShield:
        ss << "  -> " << bot_tag << " Status applied: [SHIELD] (" << mutation.value << " HP)\n";
        break;

      case WorldMutation::Event::AddedStatusOverloaded:
        ss << "  -> " << bot_tag << " Status applied: [OVERLOAD]\n";
        break;

      case WorldMutation::Event::AddedStatusOverheat:
        ss << "  -> " << bot_tag << " Status applied: [OVERHEAT] (" << mutation.value << " turns)\n";
        break;

      case WorldMutation::Event::RemovedStatusSlowed:
        ss << "  -> " << bot_tag << " Status effect expired: [SLOWED]" << Theme::RESET << "\n";
        break;
      case WorldMutation::Event::RemovedStatusShield:
        ss << "  -> " << bot_tag << " Status effect expired: [SHIELD]" << Theme::RESET << "\n";
        break;
      case WorldMutation::Event::RemovedStatusOverloaded:
        ss << "  -> " << bot_tag << " Status effect expired: [OVERLOAD]" << Theme::RESET << "\n";
        break;
      case WorldMutation::Event::RemovedStatusOverheat:
        ss << "  -> " << bot_tag << " Status effect expired: [OVERHEAT]" << Theme::RESET << "\n";
        break;

      case WorldMutation::Event::LearnedBeam:
        ss << bot_tag << " " << upgrade_color << "[SCRIPT INSTALLED]" << Theme::RESET 
           << " beam.sh mounted to core (Lv.1)\n";
        break;

      case WorldMutation::Event::LearnedPhaseShift:
        ss << bot_tag << " " << upgrade_color << "[SCRIPT INSTALLED]" << Theme::RESET 
           << " phase_shift.sh mounted to core (Lv.1)\n";
        break;

      case WorldMutation::Event::LearnedReboot:
        ss << bot_tag << " " << upgrade_color << "[SCRIPT INSTALLED]" << Theme::RESET 
           << " reboot.sh mounted to core (Lv.1)\n";
        break;

      case WorldMutation::Event::LearnedShockwave:
        ss << bot_tag << " " << upgrade_color << "[SCRIPT INSTALLED]" << Theme::RESET 
           << " shockwave.sh mounted to core (Lv.1)\n";
        break;

      case WorldMutation::Event::UpgradedBeam:
        ss << bot_tag << " " << upgrade_color << "[SCRIPT UPDATED]" << Theme::RESET 
           << " beam.sh upgraded to " << Theme::BOLD << "Lv." << mutation.value << Theme::RESET 
           << " (Damage increased)\n";
        break;

      case WorldMutation::Event::UpgradedPhaseShift:
        ss << bot_tag << " " << upgrade_color << "[SCRIPT UPDATED]" << Theme::RESET 
           << " phase_shift.sh upgraded to " << Theme::BOLD << "Lv." << mutation.value << Theme::RESET 
           << " (Energy cost reduced)\n";
        break;

      case WorldMutation::Event::UpgradedReboot:
        ss << bot_tag << " " << upgrade_color << "[SCRIPT UPDATED]" << Theme::RESET 
           << " reboot.sh upgraded to " << Theme::BOLD << "Lv." << mutation.value << Theme::RESET 
           << " (Repair output increased)\n";
        break;

      case WorldMutation::Event::UpgradedShockwave:
        ss << bot_tag << " " << upgrade_color<< "[SCRIPT UPDATED]" << Theme::RESET 
           << " shockwave.sh upgraded to " << Theme::BOLD << "Lv." << mutation.value << Theme::RESET 
           << " (Blast radius expanded)\n";
        break;

      case WorldMutation::Event::CastedBeam:
        ss << bot_tag << " " << ability_color << "RUN beam.sh" << Theme::RESET 
           << " -> Fired focused laser at (" << mutation.point.x << ", " << mutation.point.y << ")\n";
        break;

      case WorldMutation::Event::CastedPhaseShift:
        ss << bot_tag << " " << ability_color << "RUN phase_shift.sh" << Theme::RESET
           << " -> Teleported to coordinates (" << mutation.point.x << ", " << mutation.point.y << ")\n";
        break;

      case WorldMutation::Event::CastedReboot:
        ss << bot_tag << " " << ability_color << "RUN reboot.sh" << Theme::RESET 
           << " -> Self-diagnostic and recovery routine executed\n";
        break;

      case WorldMutation::Event::CastedShockwave:
        ss << bot_tag << " " << ability_color << "RUN shockwave.sh" << Theme::RESET 
           << " -> Emitted radial kinetic pulse around self\n";
        break;

      default:
        break;
    }
  }

  return ss.str();
}

std::string OutputFormater::format_help() {
  std::stringstream ss;
  ss << "\n--- Available Commands ---\n"
     << "  save | load                      - Save or restore the current turn (0 AP)\n"
     << "  move <dir | x y>                 - Move robot (1 AP)\n"
     << "  attack <dir | x y>               - Attack target (2 AP)\n"
     << "  repair <dir | x y>               - Repair target (2 AP)\n"
     << "  repair self                      - Repair yourself (2 AP)\n"
     << "  upgrade                          - Level up (requires XP and all AP)\n"
     << "  run [abilitiy]                   - Cast ability\n"
     << "  install [ability]                - Learn ability (1 SP)\n"
     << "  update [ability]                 - Upgrade ability (1 SP)\n"
     << "  scan [enemies/walls/cells]       - Show territory (map)\n"
     << "  status [scripts/effects/full]    - Show robot stats/available abilities/applied effects\n"
     << "  scripts                          - Show all available scripts to install\n"
     << "  pass / skip                      - Force end current turn\n"
     << "  end                              - End current turn\n"
     << "  clear                            - Clear screen\n"
     << "  exit                             - Return to main menu\n\n"
     << "Directions: left (l), right (r), up (u), down (d)\n"
     << "Coordinates: two numbers, e.g. 'move 3 5'\n";
  return ss.str();
}

std::string OutputFormater::format_robot_status(Robot* bot, RobotStatusType type) {
  if (bot == nullptr) {
    return "[ERR] Robot unavailable.\n";
  }

  std::stringstream ss;
  if (type == RobotStatusType::Basic || type == RobotStatusType::Full){
    ss << Theme::BOLD << "--- ROBOT TELEMETRY ---" << Theme::RESET << "\n"
      << "  Level:   [" << bot->get_level() << "] (" << bot->get_experience() << "/" << bot->get_experience_for_next_level() << " XP)\n"
      << "  Health:  [" << bot->get_health() << "/" << bot->get_max_health() << " HP]\n"
      << "  AP:      [" << bot->get_action_points_left() << "/" << bot->get_action_points() << "]\n"
      << "  Energy:  [" << bot->get_energy() << "/" << bot->get_max_energy() << " EP]\n"
      << "  SP:      [" << bot->get_ability_points() << " Script Points]\n"
      << "  Sector:  {" << bot->get_position().x << ", " << bot->get_position().y << "}\n"
      << Theme::DIM << "  --- Combat Systems ---" << Theme::RESET << "\n"
      << "  Attack DMG: [" << bot->get_attack_damage() << "] (Range: " << bot->get_attack_range() << ")\n"
      << "  Repair PWR: [" << bot->get_repair_power() << "] (Range: " << bot->get_repair_range() << ")\n";
  }

  if (type == RobotStatusType::Abilities || type == RobotStatusType::Full){
    ss << "\n" << Theme::Preset::hud_label_color << "--- INSTALLED SCRIPTS (ABILITIES) ---" << Theme::RESET << "\n";
    auto abilities = bot->get_abilities();
    if (abilities.empty()) {
      ss << Theme::DIM << "  [No scripts mounted. Use 'install <script>' to load firmware]" << Theme::RESET << "\n";
    } else {
      for (auto [name, level] : abilities) {
        RobotAbility* ability = RobotAbilityCaster::find_ability_by_name(name);
        ss << "  * " << Theme::Basic::CYAN << name << Theme::RESET 
          << " [" << Theme::BOLD << "Lv." << level << Theme::RESET << "]";
        if (ability != nullptr) {
          ss << " -> " << Theme::DIM << ability->get_stats_description(level) << Theme::RESET;
        }
        ss << "\n";
      }
    }
  }

  if (type == RobotStatusType::Effects || type == RobotStatusType::Full){
    ss << "\n" << Theme::Preset::hud_label_color << "--- ACTIVE STATUS EFFECTS ---" << Theme::RESET << "\n";
    auto statuses = bot->get_effect_statuses();
    if (statuses.empty()) {
      ss << Theme::DIM << "  [All subsystems operating normally]" << Theme::RESET << "\n";
    } else {
      for (auto status : statuses) {
        if (status != nullptr) {
          ss << "  * ";
          if (dynamic_cast<const Shield*>(status)) ss << Theme::Basic::GREEN << "[SHIELD]" << Theme::RESET << " Value: " << status->left() << " HP\n";
          else if (dynamic_cast<const Overheat*>(status)) ss << Theme::Basic::YELLOW << "[OVERHEAT]" << Theme::RESET << " Turns left: " << status->left() << "\n";
          else if (dynamic_cast<const Slowed*>(status)) ss << Theme::Basic::GRAY << "[SLOWED]" << Theme::RESET << " Turns left: " << status->left() << "\n";
          else if (dynamic_cast<const Overload*>(status)) ss << Theme::Basic::MAGENTA << "[OVERLOAD]" << Theme::RESET << " Active (blocks next cast)\n";
        }
      }
    }
  }
  return ss.str();
}

std::string OutputFormater::format_scripts_catalog(Robot* bot) {
  std::stringstream ss;
  ss << Theme::BOLD << "\n--- SCRIPT REPOSITORY (AVAILABLE PACKAGES) ---" << Theme::RESET << "\n";
  
  if (bot != nullptr) {
    ss << " Available SP: [" << Theme::TrueColor::PURPLE << bot->get_ability_points() << Theme::RESET << "]\n\n";
  }

  auto installed = (bot != nullptr) ? bot->get_abilities() : std::unordered_map<std::string, int>{};
  auto all_names = RobotAbilityCaster::get_abilities_names();

  for (auto name : all_names) {
    RobotAbility* ability = RobotAbilityCaster::find_ability_by_name(name);
    if (ability == nullptr) continue;

    int current_level = installed.contains(name) ? installed.at(name) : 0;

    ss << "  " << Theme::TrueColor::PURPLE << name << Theme::RESET;
    if (installed.contains(name)) {
      ss << " [" << Theme::Basic::GREEN << "INSTALLED" << Theme::RESET << " Lv." << current_level << "]";
    } else {
      ss << " [" << Theme::DIM << "AVAILABLE" << Theme::RESET << "]";
    }
    ss << "\n    " << Theme::DIM << "Base: " << ability->get_stats_description(1) << Theme::RESET << "\n";

    if (!installed.contains(name)) {
      ss << "    Action: " << Theme::BOLD << "install " << name << Theme::RESET << " (cost: 1 SP)\n";
    } else {
      ss << "    Action: " << Theme::BOLD << "update " << name << Theme::RESET << " (upgrade to Lv." << (current_level + 1) << ", cost: 1 SP)\n";
    }
    ss << "\n";
  }

  ss << Theme::DIM << "Run 'install <name>' to mount new script or 'update <name>' to upgrade." << Theme::RESET << "\n";
  return ss.str();
}

std::string OutputFormater::format_input_prompt(PlayerStatus status, Robot* bot){
  std::stringstream ss;
  ss << Theme::TrueColor::GREEN << "sys" << Theme::TrueColor::WHITE;
  switch (status){
    case PlayerStatus::Menu:
      ss << "@menu";
      break;
    case PlayerStatus::InGame:
      ss << "@asm";
      break;
    case PlayerStatus::Question:
      ss << "@question";
      break;
  }

  ss << Theme::TrueColor::GREEN << " ~";

  if (status == PlayerStatus::InGame && bot != nullptr){
    ss << "[HP: " << bot->get_health() << ", AP:" << bot->get_action_points_left() << "]";
  }
  ss << Theme::TrueColor::WHITE << "> " << Theme::RESET;
  return ss.str();
}

std::string OutputFormater::format_menu() {
  std::stringstream ss;
  ss << Theme::BOLD << "--- System Control Interface ---" << Theme::RESET << "\n"
     << " " << Theme::BOLD << "[1]" << Theme::RESET << " Initialize session (Play)\n"
     << " " << Theme::BOLD << "[2]" << Theme::RESET << " Load saved session (Load)\n"
     << " " << Theme::BOLD << "[3]" << Theme::RESET << " Terminate process (Exit)\n";
  return ss.str();
}

std::string OutputFormater::format_victory_message() {
  std::stringstream ss;
  ss << Theme::BOLD << "[OBJECTIVE ACHIEVED]" << Theme::RESET << "\n"
     << "  -> Sector secured. All hostile units neutralized.\n"
     << "  -> System integrity verified.\n";
  return ss.str();
}

std::string OutputFormater::format_defeat_message() {
  std::stringstream ss;
  ss << dead_unit_color << "[MISSION ABORTED: CRITICAL LOSS]" << Theme::RESET << "\n"
     << "  -> Friendly unit offline. Operational control lost.\n"
     << "  -> Connection terminated.\n";
  return ss.str();
}
