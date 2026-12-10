#pragma once
#include "TurnManager.h"
#include <string>

struct SavedSession{
  std::string mode;
  int level = 0;
  GameField* field = nullptr;
  TurnManager* turns = nullptr;
  Robot* player = nullptr;

  SavedSession() = default;
  ~SavedSession();
  SavedSession(const SavedSession&) = delete;
  SavedSession& operator=(const SavedSession&) = delete;
};

class SaveManager{
  public:
    static void save(const std::string& mode, int level, GameField& field, const TurnManager& turns);
    static void load(SavedSession& saved);
};
