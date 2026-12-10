#include "../../include/IO/ViewFormers/FieldRenderer.h"
#include "../../include/Models/Robot.h"
#include "../../include/Models/GameField.h"
#include "../../include/Service/EffectStatuses/EffectStatus.h"
#include "../../include/Service/EffectStatuses/Overheat.h"
#include "../../include/Service/EffectStatuses/Overload.h"
#include "../../include/Service/EffectStatuses/Shield.h"
#include "../../include/Service/EffectStatuses/Slowed.h"

#include <vector>
#include <unordered_map>
#include <iomanip>
#include <sstream>

void FieldRenderer::reset_colors(){
  enemy_color          = Theme::Basic::WHITE;
  ally_color           = Theme::Basic::WHITE;
  wall_color           = Theme::Basic::WHITE;
  status_color         = Theme::Basic::WHITE;
}

void FieldRenderer::set_colors(Type type){
  switch(type){
    case Type::Basic:
      enemy_color = Theme::Preset::enemy_color;
      ally_color = Theme::Preset::ally_color;
      wall_color = Theme::Preset::wall_color;
      break;
    case Type::Statuses:
      status_color = Theme::TrueColor::ORANGE;
      break;
    case Type::Walls:
      wall_color = Theme::Basic::RED;
      break;
    case Type::Enemies:
      enemy_color = Theme::Preset::enemy_color;
      break;
  }
}

std::string FieldRenderer::render(Type type){
  set_colors(type);
  std::ostringstream result;

  std::vector<Robot*> robots;
  std::vector<GameField::Point> walls;
  std::unordered_map<EffectStatus*, GameField::Point> statuses_descriptions;

  result << "    ";
  for (int x = 0; x < gamefield->get_x_size(); x++){
    result << std::setw(2) << x << " ";
  }
  result << "\n";

  for (int y = 0; y < gamefield->get_y_size(); y++){
    
    result << std::setw(2) << y << "  ";

    for (int x = 0; x < gamefield->get_x_size(); x++){
      GameField::Cell& cell = gamefield->get_cell(x, y);

      result << Theme::Preset::bracket_color << "[" << Theme::RESET;
      
      if (cell.is_occupied()){
        Robot* robot = cell.get_robot();
        if (robot != nullptr && robot->is_alive()){
          if (robot->get_id() == 0){
            result << player_color << "P" << Theme::RESET;
          } else {
            switch (robot->get_team()){
              case Team::Allies:
                result << ally_color << "A" << Theme::RESET;
                break;
              case Team::Enemies:
                result << enemy_color << "E" << Theme::RESET;
                break;
            }
          }
          if (type == Type::Basic
              || (type == Type::Enemies && robot->get_team() == Team::Enemies)){
            robots.push_back(robot);
          }
        }
      } else if (!cell.is_passable()) {
        result << wall_color << "#" << Theme::RESET;
        if (type == Type::Walls){
          walls.push_back(GameField::Point(x, y));
        }
      } else if (!cell.get_statuses().empty() && type == Type::Statuses){
        for (auto status : cell.get_statuses()){
          statuses_descriptions[status] = GameField::Point(x, y);
        }
        result << status_color << "!" << Theme::RESET;
      } else {
        result << " ";
      }

      result << Theme::Preset::bracket_color << "]" << Theme::RESET;
    }
    result << "\n";
  }

  result << "\n" << Theme::Preset::hud_label_color << "--- HUD STATUS ---" << Theme::RESET << "\n";
  switch (type){
    case Type::Enemies:
    case Type::Basic:{
      for (auto robot: robots){
        if (robot == nullptr){
          continue;
        }

        std::string_view color;
        std::string team;
        if (robot->get_team() == Team::Allies){
          color = ally_color;
          team = "ALLY";
        } else {
          color = enemy_color;
          team = "ENEMY";
        }

        if (robot->get_id() == 0){
          team = "PLAYER";
          color = player_color;
        }
    
        result << color << "[" << team << "#" << robot->get_level() << "]" << Theme::RESET
          << " HP: " << std::setw(3) << robot->get_health() << "/" << robot->get_max_health()
          << " | AP: " << robot->get_action_points_left()
          << " | Pos: (" << robot->get_position().x << ", " << robot->get_position().y << ")\n";
      }
      break;
    }
    case Type::Statuses:{
      for (auto [status, pos] : statuses_descriptions){
        if (dynamic_cast<Shield*>(status)) {
          result << Theme::Preset::shield_color << "[Shield: " << status->left() << " HP]" << Theme::RESET;
        } else if (dynamic_cast<Overheat*>(status)) {
          result << Theme::Preset::overheat_color << "[Overheat: " << status->left() << " Turns]" << Theme::RESET;
        } else if (dynamic_cast<Slowed*>(status)) {
          result << Theme::Preset::slow_color << "[Slowed: " << status->left() << " Turns]" << Theme::RESET;
        } else if (dynamic_cast<Overload*>(status)) {
          result << Theme::Preset::overload_color << "[Overload] " << Theme::RESET;
        }
        result << " | Pos : (" << pos.x << ", " << pos.y << ")\n";
      }
      break;
    }
    case Type::Walls:{
      for (auto pos : walls){
        result << wall_color << "[Wall] | Pos: (" << pos.x << ", " << pos.y << ")\n";
      }
      break;
    }
  }

  result << Theme::Preset::hud_label_color << "------------------" << Theme::RESET << "\n";
  reset_colors();
  return result.str();
}
