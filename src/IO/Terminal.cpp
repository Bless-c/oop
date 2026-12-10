#include "../include/IO/Terminal.h"
#include "../include/Models/Robot.h"

#include <stdexcept>

std::string Terminal::get_input(){
  show_input_prompt();
  std::string input = "";
  if (!std::getline(std::cin, input)) throw std::runtime_error("Input closed");
  return input;
}

std::string Terminal::sanitaze_input(std::string& raw){
  std::string clean;
  for (char c : raw){
    if (c != '[' && c != ']' && c != '(' && c != ')'){
      clean += static_cast<char>(std::tolower(c));
    }
  }
  return clean;
}

bool Terminal::is_command_allowed_based_on_status(const Command& command){
  Command::Instruction instr = command.instruction;
  if (instr == Command::Instruction::Exit || instr == Command::Instruction::Help || instr == Command::Instruction::Clear){
    return true;
  }
  switch (status){
    case PlayerStatus::Menu:
      if (instr == Command::Instruction::Play || instr == Command::Instruction::Load){
        return true;
      }
      break;
    case PlayerStatus::InGame:
      if (instr == Command::Instruction::Save || instr == Command::Instruction::Load || instr == Command::Instruction::Move || instr == Command::Instruction::Interact
          || instr == Command::Instruction::Attack || instr == Command::Instruction::Repair
          || instr == Command::Instruction::Upgrade || instr == Command::Instruction::Cast
          || instr == Command::Instruction::LearnAbility || instr == Command::Instruction::UpgradeAbility
          || instr == Command::Instruction::Status || instr == Command::Instruction::Catalog
          || instr == Command::Instruction::Scan 
          || instr == Command::Instruction::Pass || instr == Command::Instruction::End){
        return true;
      }
      break;
  }

  return false;
}

Terminal::Terminal(){
  output_formater = new OutputFormater();
  command_parser = new CommandParser();
}

Terminal::~Terminal(){
  delete output_formater;
  delete field_renderer;
  delete command_parser;
}

bool Terminal::init_controls(){
  if (!command_parser->load_controls()){
    out << "[WARN] Couldn't load controls, using default configuration.\n";
    return false;
  }
  return true;
}

void Terminal::set_output_formater(OutputFormater* output_formater){
  if (output_formater == nullptr){
    throw std::invalid_argument("OutputFormater cannot be nullptr");
  }
  this->output_formater = output_formater;
}

void Terminal::set_field_renderer(FieldRenderer* field_renderer){
  if (field_renderer == nullptr){
    throw std::invalid_argument("FieldRenderer cannot be nullptr");
  }
  delete this->field_renderer;
  this->field_renderer = field_renderer;
}

bool Terminal::ask_question(std::string question){
  PlayerStatus old_status = status;
  status = PlayerStatus::Question;
  out << question << std::endl;
  std::string raw = get_input();
  std::string input = sanitaze_input(raw);
  status = old_status;
  if (input == "yes" || input == "y") {
    return true;
  } else {
    return false;
  }
}

Command Terminal::get_command(){
  std::string str = get_input();
  str = sanitaze_input(str);
  Command command = command_parser->parse_command(str);
  while (!is_command_allowed_based_on_status(command)){
    out << "[ERR] Incorrect input: '" << str << "' Type 'help' for ISA.\n";
    str = get_input();
    str = sanitaze_input(str);
    command = command_parser->parse_command(str);
  }
  
  return command;
}

void Terminal::show_menu(){
  out << output_formater->format_menu();
}

void Terminal::show_input_prompt(){
  out << output_formater->format_input_prompt(status, player_bot);
}

void Terminal::print_victory_msg(){
  out << output_formater->format_victory_message();
}

void Terminal::print_defeat_msg(){
  out << output_formater->format_defeat_message();
}

void Terminal::print_gamefield(FieldRenderer::Type type){
  if (field_renderer == nullptr){
    throw std::invalid_argument("Cannot render field because field_renderer is nullptr");
  }
  out << field_renderer->render(type);
}

void Terminal::print_help(){
  out << output_formater->format_help();
}

void Terminal::print_robot_status(Robot* bot, OutputFormater::RobotStatusType type){
  if (bot == nullptr){
    throw std::logic_error("cannot use terminal due to nullptr of player robot");
  }
  out << output_formater->format_robot_status(bot, type);
}

void Terminal::print_scripts_catalog(Robot* bot){
  if (bot == nullptr){
    throw std::logic_error("cannot use terminal due to nullptr of player robot");
  }
  out << output_formater->format_scripts_catalog(bot);
}

void Terminal::print_command_result(const CommandResult& result){
  out << output_formater->format_command_result(result);
}
void Terminal::print_command_result(const std::vector<CommandResult>& results){
  for (auto result : results){
    print_command_result(result);
  }
}

void Terminal::clear(){
  out << "\033[2J\033[1;1H";
}
