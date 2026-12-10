#pragma once

#include "../DTO/Command.h"

#include <unordered_map>

class CommandParser{
  inline static const std::unordered_map<std::string, Command::Instruction> basic_controls = {
    {"save", Command::Instruction::Save},
    {"load", Command::Instruction::Load},
    {"play",    Command::Instruction::Play},
    {"exit",    Command::Instruction::Exit},
    {"move",    Command::Instruction::Move},
    {"attack",  Command::Instruction::Attack},
    {"repair",  Command::Instruction::Repair},
    {"upgrade", Command::Instruction::Upgrade},
    {"status",  Command::Instruction::Status},
    {"scripts", Command::Instruction::Catalog},
    {"scan",    Command::Instruction::Scan},
    {"help",    Command::Instruction::Help},
    {"skip",    Command::Instruction::Pass},
    {"end",     Command::Instruction::End},
    {"clear",   Command::Instruction::Clear},
    {"run",     Command::Instruction::Cast},
    {"install", Command::Instruction::LearnAbility},
    {"update",  Command::Instruction::UpgradeAbility}
  };
  std::unordered_map<std::string, Command::Instruction> active_controls = basic_controls;

  Command::Instruction string_to_instruction(const std::string& str) const;

  public:
    bool load_controls(const std::string& config = "config/controls.txt");
    Command parse_command(std::string& raw);
};
