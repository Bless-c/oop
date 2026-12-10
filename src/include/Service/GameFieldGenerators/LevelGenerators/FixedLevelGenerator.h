#pragma once

#include "../GameFieldGenerator.h"

#include <string>
#include <vector>

class FixedLevelGenerator : public GameFieldGenerator{
  std::vector<std::string> level_files;

  public:
    FixedLevelGenerator(std::vector<std::string> files = {"levels/level1.txt", "levels/level2.txt"});

    bool has_next_level(int current_level) const override;
    GameField* generate(int level) override;
};
