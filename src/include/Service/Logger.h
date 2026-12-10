#pragma once

#include <array>
#include <fstream>
#include <filesystem>
#include <string>
#include <stdexcept>

enum class LogLevel{
  ProgramInfo,
  GameInfo,
  ProgramError,
  GameError
};

using LogLevels = std::array<bool, 4>;

class Logger{
  LogLevels levels;

  protected:
    virtual void write(LogLevel level, const std::string& line) = 0;

  public:
    explicit Logger(const LogLevels& levels) : levels(levels) {}
    virtual ~Logger() = default;

    bool enabled(LogLevel level) const;
    void log(LogLevel level, const std::string& message);
};

template<bool SplitFiles>
class FileLogger : public Logger{
  std::ofstream info_file;
  std::ofstream error_file;

  protected:
    void write(LogLevel level, const std::string& line) override{
      bool error = level == LogLevel::ProgramError || level == LogLevel::GameError;
      std::ofstream& file = SplitFiles && error ? error_file : info_file;
      if (!file.is_open()){
        std::filesystem::create_directory("log");
        const char* path = SplitFiles ? (error ? "log/errors.log" : "log/info.log") : "log/game.log";
        file.open(path, std::ios::app);
        if (!file){
          throw std::runtime_error(std::string("Cannot open log: ") + path);
        }
      }
      file << line << std::endl;
      if (!file){
        throw std::runtime_error("Cannot write log");
      }
    }

  public:
    explicit FileLogger(const LogLevels& levels) : Logger(levels) {}
};

struct TurnResult;

LogLevels read_log_levels();
void log_turn(Logger& logger, const TurnResult& result);
