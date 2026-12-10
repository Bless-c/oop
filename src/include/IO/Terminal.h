#pragma once

#include "ViewFormers/FieldRenderer.h"
#include "CommandParser.h"
#include "ViewFormers/OutputFormater.h"
#include "../Enums/PlayerStatus.h"

#include <memory>
#include <iostream>

class Terminal{
  std::ostream& out = std::cout;

  OutputFormater* output_formater = nullptr;
  FieldRenderer* field_renderer = nullptr;
  CommandParser* command_parser = nullptr;

  PlayerStatus status = PlayerStatus::Menu;
  Robot* player_bot = nullptr;

  std::string get_input();
  std::string sanitaze_input(std::string& raw);
  bool is_command_allowed_based_on_status(const Command& command);

  public:
    Terminal();
    ~Terminal();
    bool init_controls();
    void set_output_formater(OutputFormater* output_formater);
    void set_field_renderer(FieldRenderer* field_renderer);
    void set_command_parser(CommandParser* command_parser);
    void set_status(PlayerStatus status) { this->status = status; }
    void set_player_robot(Robot* bot) { player_bot = bot; }

    bool ask_question(std::string question);
    Command get_command();

    void show_menu();
    void show_input_prompt();

    void print_victory_msg();
    void print_defeat_msg();
    void print_gamefield(FieldRenderer::Type type);
    void print_help();
    void print_robot_status(Robot* robot, OutputFormater::RobotStatusType type);
    void print_scripts_catalog(Robot* bot);
    void print_command_result(const CommandResult& result);
    void print_command_result(const std::vector<CommandResult>& results);

    void clear();
};
