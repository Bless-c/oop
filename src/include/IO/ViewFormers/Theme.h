#pragma once

#include <string_view>

namespace Theme{

  inline constexpr std::string_view RESET     = "\033[0m";
  inline constexpr std::string_view BOLD      = "\033[1m";
  inline constexpr std::string_view DIM       = "\033[2m";

  namespace Basic{
    inline constexpr std::string_view RED       = "\033[1;31m";
    inline constexpr std::string_view GREEN     = "\033[1;32m";
    inline constexpr std::string_view YELLOW    = "\033[1;33m";
    inline constexpr std::string_view BLUE      = "\033[1;34m";
    inline constexpr std::string_view MAGENTA   = "\033[1;35m";
    inline constexpr std::string_view CYAN      = "\033[1;36m";
    inline constexpr std::string_view GRAY      = "\033[1;90m";
    inline constexpr std::string_view WHITE     = "\033[1;37m";
  }

  namespace TrueColor{
    inline constexpr std::string_view ORANGE    = "\033[38;2;249;115;22m";
    inline constexpr std::string_view CRIMSON   = "\033[38;2;232;36;60m";
    inline constexpr std::string_view PURPLE    = "\033[38;2;163;85;247m";
    inline constexpr std::string_view VIOLET    = "\033[38;2;217;70;239m";
    inline constexpr std::string_view SLATE     = "\033[38;2;100;116;139m";
    inline constexpr std::string_view GREEN     = "\033[38;2;152;187;108m";
    inline constexpr std::string_view AQUA      = "\033[38;2;122;168;159m";
    inline constexpr std::string_view WHITE     = "\033[38;2;220;215;186m";
  }

  namespace Preset{
    inline constexpr std::string_view player_color      = Basic::CYAN;
    inline constexpr std::string_view ally_color        = Basic::GREEN;
    inline constexpr std::string_view enemy_color       = TrueColor::CRIMSON;
    inline constexpr std::string_view wall_color        = TrueColor::SLATE;
    inline constexpr std::string_view bracket_color     = Theme::DIM;
    inline constexpr std::string_view hud_label_color   = TrueColor::PURPLE;
    inline constexpr std::string_view overheat_color    = Theme::TrueColor::ORANGE;
    inline constexpr std::string_view overload_color    = Theme::Basic::YELLOW;
    inline constexpr std::string_view slow_color        = Theme::Basic::GRAY;
    inline constexpr std::string_view shield_color      = Theme::TrueColor::AQUA;
  }
}

