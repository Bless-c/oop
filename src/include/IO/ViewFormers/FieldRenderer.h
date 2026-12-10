#pragma once

#include "Theme.h"
#include "string_view"

class GameField;

class FieldRenderer{
  public:
    enum class Type{
      Basic, Statuses, Walls, Enemies
    };

  private:
    GameField* gamefield;

    std::string_view player_color         = Theme::Preset::player_color;
    std::string_view enemy_color          = Theme::Basic::WHITE;
    std::string_view ally_color           = Theme::Basic::WHITE;
    std::string_view wall_color           = Theme::Basic::WHITE;
    std::string_view status_color         = Theme::Basic::WHITE;

  void reset_colors();
  void set_colors(Type type);

  public:

    FieldRenderer(GameField* gamefield) : gamefield(gamefield) {}
    std::string render(Type type);
};
