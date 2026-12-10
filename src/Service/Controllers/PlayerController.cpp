#include "../../include/Service/Controllers/PlayerController.h"
#include "../../include/Enums/Interrupt.h"

#include <sstream>

PlayerController::PlayerController(Robot* robot) : Controller(robot){
  robot->become_player_robot();
}

Command PlayerController::output_command(){
  Command output_command = command;
  command.instruction = Command::Instruction::Unknown;
  return output_command;
}

TurnResult PlayerController::make_turn(){
  if (bot == nullptr || !bot->is_alive()){
    throw std::logic_error("Cannot perform actions without bot");
  }

  if (command.instruction == Command::Instruction::Unknown){
    return TurnResult(Interrupt::INPUT, {});
  }

  if (command.instruction == Command::Instruction::Status 
      || command.instruction == Command::Instruction::Catalog
      || command.instruction == Command::Instruction::Scan
      || command.instruction == Command::Instruction::Help
      || command.instruction == Command::Instruction::Clear){
    return TurnResult(Interrupt::PRINT, {});
  }

  if (command.instruction == Command::Instruction::Pass){
    return TurnResult(Interrupt::OK, {});
  }

  if (command.instruction == Command::Instruction::End){
    if (bot->get_action_points_left() > 0){
      return TurnResult(Interrupt::FAIL, {CommandResult(CommandResult::FailureReason::APLeft, {})});
    }
    return TurnResult(Interrupt::OK, {});
  }

  if (command.instruction == Command::Instruction::Exit){
    return TurnResult(Interrupt::MENU, {});
  }



  CommandResult result = CommandExecutor::execute(bot, command);
  if (result.failure == CommandResult::FailureReason::AlreadyOccupied){
    return TurnResult(Interrupt::QUESTION, {result});
  }

  if (result.failure != CommandResult::FailureReason::None){
    return TurnResult(Interrupt::FAIL, {result});
  } else {
    return TurnResult(Interrupt::OUTPUT, {result});
  }
}
