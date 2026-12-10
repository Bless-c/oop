#pragma once

#include "../../Models/Robot.h"
#include "../CommandExecutor.h"
#include "../../DTO/TurnResult.h"

class GameField;

class Controller{
  protected:
    Robot* bot;
    GameField* gamefield;

  public:
    Controller(Robot* robot);
    
    virtual ~Controller();

    // Getters
    Robot* get_robot() const { return bot; }
    GameField* get_gamefield() const { return gamefield; }
    bool is_robot_alive() { return bot->is_alive(); }

    // Logic
    virtual void prepare_for_next_turn();

    virtual TurnResult make_turn() = 0;

};
