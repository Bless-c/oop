#include "../include/Service/Logger.h"
#include "../include/DTO/TurnResult.h"
#include "../include/Models/Robot.h"

#include <iostream>

namespace{
  constexpr std::array<const char*, 4> names{
    "program_info", "game_info", "program_error", "game_error"
  };
}

bool Logger::enabled(LogLevel level) const{
  return levels[static_cast<std::size_t>(level)];
}

void Logger::log(LogLevel level, const std::string& message){
  if (!enabled(level)){
    return;
  }
  try{
    write(level, "[" + std::string(names[static_cast<std::size_t>(level)]) + "] " + message);
  } catch (const std::runtime_error& error){
    levels.fill(false);
    std::cerr << "[WARN] " << error.what() << ". Logging disabled.\n";
  }
}

LogLevels read_log_levels(){
  LogLevels levels{};
  std::ifstream config("config/logging.cfg");
  if (!config){
    throw std::runtime_error("Cannot read config/logging.cfg");
  }
  std::string name;
  while (config >> name){
    bool found = false;
    for (std::size_t i = 0; i < names.size(); ++i){
      if (name == names[i]){
        levels[i] = true;
        found = true;
        break;
      }
    }
    if (!found){
      throw std::runtime_error("Unknown log level: " + name);
    }
  }
  if (!config.eof()){
    throw std::runtime_error("Cannot read config/logging.cfg");
  }
  return levels;
}

static const char* event_name(WorldMutation::Event value){
  using Event = WorldMutation::Event;
  switch (value){
    case Event::DamageTaken: return "DamageTaken";
    case Event::HealthRestored: return "HealthRestored";
    case Event::ExperienceGained: return "ExperienceGained";
    case Event::Relocated: return "Relocated";
    case Event::APConsumed: return "APConsumed";
    case Event::AbilityPointsConsumed: return "AbilityPointsConsumed";
    case Event::EnergyConsumed: return "EnergyConsumed";
    case Event::Died: return "Died";
    case Event::Moved: return "Moved";
    case Event::Attacked: return "Attacked";
    case Event::Repaired: return "Repaired";
    case Event::RepairedSelf: return "RepairedSelf";
    case Event::Upgraded: return "Upgraded";
    case Event::LearnedBeam: return "LearnedBeam";
    case Event::LearnedPhaseShift: return "LearnedPhaseShift";
    case Event::LearnedReboot: return "LearnedReboot";
    case Event::LearnedShockwave: return "LearnedShockwave";
    case Event::UpgradedBeam: return "UpgradedBeam";
    case Event::UpgradedPhaseShift: return "UpgradedPhaseShift";
    case Event::UpgradedReboot: return "UpgradedReboot";
    case Event::UpgradedShockwave: return "UpgradedShockwave";
    case Event::CastedBeam: return "CastedBeam";
    case Event::CastedPhaseShift: return "CastedPhaseShift";
    case Event::CastedReboot: return "CastedReboot";
    case Event::CastedShockwave: return "CastedShockwave";
    case Event::DamageBlockedByShield: return "DamageBlockedByShield";
    case Event::OverheatDamageTaken: return "OverheatDamageTaken";
    case Event::Overloaded: return "Overloaded";
    case Event::Slowed: return "Slowed";
    case Event::RemovedStatusSlowed: return "RemovedStatusSlowed";
    case Event::RemovedStatusShield: return "RemovedStatusShield";
    case Event::RemovedStatusOverloaded: return "RemovedStatusOverloaded";
    case Event::RemovedStatusOverheat: return "RemovedStatusOverheat";
    case Event::AddedStatusSlowed: return "AddedStatusSlowed";
    case Event::AddedStatusShield: return "AddedStatusShield";
    case Event::AddedStatusOverloaded: return "AddedStatusOverloaded";
    case Event::AddedStatusOverheat: return "AddedStatusOverheat";
    case Event::EndOfTurn: return "EndOfTurn";
    case Event::Fail: return "Fail";
  }
  return "Unknown";
}

static const char* failure_name(CommandResult::FailureReason value){
  using FailureReason = CommandResult::FailureReason;
  switch (value){
    case FailureReason::None: return "None";
    case FailureReason::NotEnoughArguments: return "NotEnoughArguments";
    case FailureReason::WrongArguments: return "WrongArguments";
    case FailureReason::APLeft: return "APLeft";
    case FailureReason::NotEnoughAP: return "NotEnoughAP";
    case FailureReason::NotEnoughAbilityPoints: return "NotEnoughAbilityPoints";
    case FailureReason::NotEnoughEnergy: return "NotEnoughEnergy";
    case FailureReason::NotEnoughExperience: return "NotEnoughExperience";
    case FailureReason::OutOfRange: return "OutOfRange";
    case FailureReason::EmptyCell: return "EmptyCell";
    case FailureReason::TargetDead: return "TargetDead";
    case FailureReason::ImpassableCell: return "ImpassableCell";
    case FailureReason::AlreadyOccupied: return "AlreadyOccupied";
    case FailureReason::AbilityNotFound: return "AbilityNotFound";
    case FailureReason::AbilityNotLearned: return "AbilityNotLearned";
    case FailureReason::AbilityAlreadyLearned: return "AbilityAlreadyLearned";
    case FailureReason::Slowed: return "Slowed";
    case FailureReason::Overloaded: return "Overloaded";
  }
  return "Unknown";
}

void log_turn(Logger& logger, const TurnResult& result){
  if (!result.bot){
    return;
  }
  bool info = logger.enabled(LogLevel::GameInfo);
  bool errors = logger.enabled(LogLevel::GameError);
  if (!info && !errors){
    return;
  }

  std::string actor = "Robot " + std::to_string(result.bot->get_id());
  for (const CommandResult& command : result.results){
    if (errors && command.failure != CommandResult::FailureReason::None){
      logger.log(LogLevel::GameError, actor + ": " + failure_name(command.failure));
    }
    if (info){
      for (const WorldMutation& mutation : command.mutations){
        std::string subject = actor;
        if (mutation.bot && mutation.bot != result.bot){
          subject += ", affected robot " + std::to_string(mutation.bot->get_id());
        }
        logger.log(LogLevel::GameInfo, subject + ": " + event_name(mutation.event) +
            " (" + std::to_string(mutation.point.x) + ", " + std::to_string(mutation.point.y) +
            "), value=" + std::to_string(mutation.value));
      }
    }
  }
  if (info && (result.interruption == Interrupt::OK || result.interruption == Interrupt::VICTORY ||
      result.interruption == Interrupt::DEFEAT)){
    logger.log(LogLevel::GameInfo, actor + ": turn ended");
  }
}
