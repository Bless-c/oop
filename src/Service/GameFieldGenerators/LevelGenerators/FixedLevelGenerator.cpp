#include "../../../include/Service/GameFieldGenerators/LevelGenerators/FixedLevelGenerator.h"
#include "../../../include/Models/Robot.h"

#include <fstream>
#include <stdexcept>

FixedLevelGenerator::FixedLevelGenerator(std::vector<std::string> files){
  level_files = files;
}

bool FixedLevelGenerator::has_next_level(int current_level) const {
  return current_level < static_cast<int>(level_files.size());
}

GameField* FixedLevelGenerator::generate(int level){
  controllers.clear();
  int idx = level - 1;
  if (idx < 0 || idx >= static_cast<int>(level_files.size())){
    throw std::out_of_range("Level file index out of range");
  }

  std::ifstream file(level_files[idx]);
  if (!file.is_open()){
    throw std::runtime_error("Cannot open level file: " + level_files[idx]);
  }

  int width = 0;
  int height = 0;
  if (!(file >> width >> height)){
    throw std::runtime_error("Invalid level header in: " + level_files[idx]);
  }

  std::string line;
  std::getline(file, line);

  std::vector<std::string> grid;
  std::vector<bool> passable;
  passable.reserve(width * height);

  for (int y = 0; y < height; y++){
    if (!std::getline(file, line)){
      line.clear();
    }
    grid.push_back(line);
    for (int x = 0; x < width; x++){
      char c = (x < static_cast<int>(line.size())) ? line[x] : '.';
      passable.push_back(c != '#');
    }
  }

  GameField* field = new GameField(width, height, passable);

  for (int y = 0; y < height; y++){
    for (int x = 0; x < width && x < static_cast<int>(grid[y].size()); x++){
      char c = grid[y][x];
      GameField::Point pt(x, y);

      if (c == 'P'){
        Robot* player = new Robot(field, pt, Team::Allies);
        controllers.push_back(new PlayerController(player));
      } else if (c == 'E'){
        Robot* enemy = new Robot(field, pt, Team::Enemies);
        if (level > 1){
          enemy->set_level(level);
          enemy->set_health(enemy->get_max_health());
        }
        controllers.push_back(new AiController(enemy, AiController::Behavior::aggressive));
      } else if (c == 'A'){
        Robot* ally = new Robot(field, pt, Team::Allies);
        controllers.push_back(new AiController(ally, AiController::Behavior::supportive));
      } else if (c == 'H'){
        field->get_cell(pt).add_status(new Overheat(2));
      } else if (c == 'S'){
        field->get_cell(pt).add_status(new Shield(20));
      } else if (c == 'L'){
        field->get_cell(pt).add_status(new Slowed(2));
      } else if (c == 'O'){
        field->get_cell(pt).add_status(new Overload());
      }
    }
  }

  return field;
}
