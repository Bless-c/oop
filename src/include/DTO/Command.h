#pragma once

#include <string>
#include <vector>

struct Command{
  enum class Instruction{
    Play, Save, Load, Exit,
    Move, Interact, Attack, Repair, Upgrade, Cast, LearnAbility, UpgradeAbility, Status, Catalog, Scan, Help, Pass, End,
    Clear,
    Unknown
  };

  Instruction instruction = Instruction::Unknown;
  std::vector<std::string> args {"", ""};
};
