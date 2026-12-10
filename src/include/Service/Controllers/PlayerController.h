#pragma once

#include "Controller.h"

#include <optional>

class PlayerController : public Controller {
  Command command;

  void execute_status();

  public:
    PlayerController(Robot* robot);

    void input_command(Command command) { this->command = command; }
    Command output_command();

    TurnResult make_turn() override;
};
