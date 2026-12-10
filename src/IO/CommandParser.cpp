#include "../include/IO/CommandParser.h"

#include <sstream>
#include <fstream>
#include <unordered_set>

bool CommandParser::load_controls(const std::string& filepath) {
  std::ifstream file(filepath);
  if (!file.is_open()) {
    active_controls = basic_controls;
    return false;
  }

  std::unordered_map<std::string, Command::Instruction> temp_controls;
  std::unordered_set<Command::Instruction> assigned_instructions;

  std::string line;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }

    size_t delim = line.find('=');
    if (delim == std::string::npos) {
      active_controls = basic_controls;
      return false;
    }

    std::string key = line.substr(0, delim);
    std::string cmd_name = line.substr(delim + 1);

    auto cmd_it = basic_controls.find(cmd_name);
    if (key.empty() || cmd_it == basic_controls.end()) {
      active_controls = basic_controls;
      return false;
    }

    Command::Instruction instr = cmd_it->second;

    if (temp_controls.find(key) != temp_controls.end()) {
      active_controls = basic_controls;
      return false;
    }

    if (assigned_instructions.find(instr) != assigned_instructions.end()) {
      active_controls = basic_controls;
      return false;
    }

    temp_controls[key] = instr;
    assigned_instructions.insert(instr);
  }

  if (assigned_instructions.size() != basic_controls.size()) {
    active_controls = basic_controls;
    return false;
  }

  active_controls = std::move(temp_controls);
  return true;
}

Command::Instruction CommandParser::string_to_instruction(const std::string& str) const {
  auto it = active_controls.find(str);
  if (it != active_controls.end()) {
    return it->second;
  }
  return Command::Instruction::Unknown;
}

Command CommandParser::parse_command(std::string& str){
  std::stringstream ss(str);
  std::string operation;
  ss >> operation;

  std::vector<std::string> args;
  std::string arg;
  while (ss >> arg) {
    args.push_back(arg);
  }
  return Command(string_to_instruction(operation), args);
}
