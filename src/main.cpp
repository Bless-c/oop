#include "include/Service/Logger.h"
#include "include/Service/SaveManager.h"
#include "include/Game.h"
#include "include/IO/Terminal.h"
#include "include/IO/ViewFormers/FieldRenderer.h"
#include "include/IO/ViewFormers/OutputFormater.h"
#include "include/Service/GameFieldGenerators/LevelGenerators/EndlessLevelGenerator.h"
#include "include/Service/GameFieldGenerators/LevelGenerators/FixedLevelGenerator.h"
#include "include/Service/GameFieldGenerators/LevelGenerators/RandomLevelGenerator.h"

#include <iostream>
#include <string>

void load_session(SavedSession& saved, Logger& logger){
  logger.log(LogLevel::ProgramInfo, "Loading game.sav");
  SaveManager::load(saved);
  logger.log(LogLevel::ProgramInfo, "Loaded " + saved.mode + " level " + std::to_string(saved.level));
}

template <typename LevelGenerator>
void run_session(Game<LevelGenerator>& game, Terminal& terminal, const std::string& mode, SavedSession& saved, Logger& logger){
  terminal.set_status(PlayerStatus::InGame);
  terminal.set_player_robot(game.get_player_robot());
  terminal.set_field_renderer(new FieldRenderer(game.get_gamefield()));
  terminal.clear();

  while (true){
    TurnResult result = game.step();

    if (result.interruption == Interrupt::OK){
      terminal.print_command_result(result.results);
      continue;
    }

    switch (result.interruption){
      case Interrupt::INPUT:
        while (true) {
          Command command = terminal.get_command();
          try {
            if (command.instruction == Command::Instruction::Load){
              load_session(saved, logger);
              return;
            }
            if (command.instruction == Command::Instruction::Save) {
              logger.log(LogLevel::ProgramInfo, "Saving game.sav");
              SaveManager::save(mode, game.get_current_level(), *game.get_gamefield(), *game.get_turn_manager());
              logger.log(LogLevel::ProgramInfo, "Saved game.sav");
              std::cout << "[SYSTEM] Game saved.\n";
              continue;
            }
          } catch (const std::exception& e) {
            std::string operation = command.instruction == Command::Instruction::Load ? "Load" : "Save";
            logger.log(LogLevel::ProgramError, operation + " failed: " + e.what());
            std::cout << "[ERR] " << e.what() << '\n';
            continue;
          }
          game.submit_command(command);
          break;
        }
        break;

      case Interrupt::OUTPUT:
      case Interrupt::FAIL:
        terminal.print_command_result(result.results);
        game.pop_last_command();
        game.resolve_interruption();
        break;

      case Interrupt::QUESTION:{
        if (!result.results.empty() && result.results[0].failure == CommandResult::FailureReason::AlreadyOccupied){
          bool answer = terminal.ask_question("Cannot move to cell - would you like to interact with robot on cell? [Yes/No]");
          if (answer){
            Command command = game.pop_last_command();
            command.instruction = Command::Instruction::Interact;
            game.submit_command(command);
          } else {
            game.pop_last_command();
            game.resolve_interruption();
          }
        } else {
          game.resolve_interruption();
        }
        break;
      }

      case Interrupt::PRINT:{
        Command command = game.pop_last_command();
        switch (command.instruction){
          case Command::Instruction::Status:{
            OutputFormater::RobotStatusType type = OutputFormater::RobotStatusType::Basic;
            if (command.args.empty()) type = OutputFormater::RobotStatusType::Basic;
            else if (command.args[0] == "full") type = OutputFormater::RobotStatusType::Full;
            else if (command.args[0] == "scripts") type = OutputFormater::RobotStatusType::Abilities;
            else if (command.args[0] == "effects") type = OutputFormater::RobotStatusType::Effects;
            terminal.print_robot_status(game.get_current_robot(), type);
            break;
          }
          case Command::Instruction::Catalog:
            terminal.print_scripts_catalog(game.get_current_robot());
            break;
          case Command::Instruction::Scan:{
            FieldRenderer::Type type = FieldRenderer::Type::Basic;
            if (command.args.empty()) type = FieldRenderer::Type::Basic;
            else if (command.args[0] == "walls") type = FieldRenderer::Type::Walls;
            else if (command.args[0] == "cells") type = FieldRenderer::Type::Statuses;
            else if (command.args[0] == "enemies") type = FieldRenderer::Type::Enemies;
            terminal.print_gamefield(type);
            break;
          }
          case Command::Instruction::Help:
            terminal.print_help();
            break;
          case Command::Instruction::Clear:
            terminal.clear();
            break;
          default:
            break;
        }
        game.resolve_interruption();
        break;
      }

      case Interrupt::LEVEL_COMPLETE:
        terminal.set_player_robot(game.get_player_robot());
        terminal.set_field_renderer(new FieldRenderer(game.get_gamefield()));
        terminal.clear();
        std::cout << "[SYSTEM] Level " << game.get_current_level() << " initialized.\n";
        break;

      case Interrupt::MENU:
        logger.log(LogLevel::ProgramInfo, "Returned to menu");
        game.pop_last_command();
        game.resolve_interruption();
        return;

      case Interrupt::VICTORY:
        logger.log(LogLevel::GameInfo, "Victory");
        terminal.print_victory_msg();
        return;
      case Interrupt::DEFEAT:
        logger.log(LogLevel::GameInfo, "Defeat");
        terminal.print_defeat_msg();
        return;

      default:
        break;
    }
  }
}

template<typename Generator>
void start_session(Terminal& terminal, const std::string& mode, SavedSession& saved, Logger& logger){
  if (saved.field){
    Game<Generator> game(saved.level, saved.field, saved.turns, saved.player, &logger);
    saved.field = nullptr;
    saved.turns = nullptr;
    saved.player = nullptr;
    run_session(game, terminal, mode, saved, logger);
    return;
  }
  logger.log(LogLevel::ProgramInfo, "Starting new game: " + mode);
  Game<Generator> game(&logger);
  run_session(game, terminal, mode, saved, logger);
}

int run_program(Logger& logger) try{
  Terminal terminal;
  if (!terminal.init_controls()){
    logger.log(LogLevel::ProgramError, "Invalid or missing controls; using defaults");
    if (!terminal.ask_question("Continue with default controls? [Yes/No]")){
      return 0;
    }
  }

  while (true) {
    terminal.set_status(PlayerStatus::Menu);
    terminal.set_player_robot(nullptr);
    terminal.show_menu();
    Command command = terminal.get_command();
    if (command.instruction == Command::Instruction::Exit){
      logger.log(LogLevel::ProgramInfo, "Exited program");
      return 0;
    }
    SavedSession saved;
    std::string mode;
    if (command.instruction == Command::Instruction::Load) {
      try {
        load_session(saved, logger);
      } catch (const std::exception& e) {
        logger.log(LogLevel::ProgramError, std::string("Load failed: ") + e.what());
        std::cout << "[ERR] " << e.what() << '\n';
        continue;
      }
    } else if (command.instruction == Command::Instruction::Play) {
      std::cout << "Select mode: [1] fixed [2] random [3] endless\n> ";
      std::string choice;
      if (!std::getline(std::cin,choice)) return 0;
      if (choice == "1") mode = "fixed";
      else if (choice == "2") mode = "random";
      else if (choice == "3") mode = "endless";
      else continue;
    } else {
      if (command.instruction == Command::Instruction::Help) terminal.print_help();
      if (command.instruction == Command::Instruction::Clear) terminal.clear();
      continue;
    }

    do {
      if (saved.field){
        mode = saved.mode;
      }
      if (mode == "fixed"){
        start_session<FixedLevelGenerator>(terminal, mode, saved, logger);
      } else if (mode == "random"){
        start_session<RandomLevelGenerator<3>>(terminal, mode, saved, logger);
      } else {
        start_session<EndlessLevelGenerator>(terminal, mode, saved, logger);
      }
    } while (saved.field);
  }
} catch (const std::exception& e){
  logger.log(LogLevel::ProgramError, e.what());
  std::cerr << e.what() << '\n';
  return 1;
}

int main(int argc, char* argv[]){
  bool split = argc == 2 && std::string(argv[1]) == "--split-logs";
  if (argc != 1 && !split){
    std::cerr << "Usage: " << argv[0] << " [--split-logs]\n";
    return 1;
  }
  LogLevels levels{};
  try{
    levels = read_log_levels();
  } catch (const std::runtime_error& error){
    std::cerr << "[WARN] " << error.what() << ". Logging disabled.\n";
  }
  if (split){
    FileLogger<true> logger(levels);
    return run_program(logger);
  }
  FileLogger<false> logger(levels);
  return run_program(logger);
}
