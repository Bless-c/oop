#pragma once

#include "Controllers/PlayerController.h"
#include "Controllers/Controller.h"
#include "../DTO/TurnResult.h"

#include <queue>
#include <unordered_set>

class TurnManager{
  bool interrupted = false;
  PlayerController* player_controller = nullptr;
  std::deque<Controller*> turn_queue;
  std::vector<Robot*> registered_robots;

  void cleanup_dead_robots();
  bool is_queue_have_enemies();

  public:
    const auto& get_turn_queue() const { return turn_queue; }
    ~TurnManager();

    void register_controller(Controller* controller);

    void input_command(Command command);
    Command output_command();

    void resolve_interruption() { interrupted = false; }
    bool is_interrupted() { return interrupted; }

    bool can_make_turn();
    TurnResult turn();

    Robot* get_current_robot() { return turn_queue.front()->get_robot(); }
    std::vector<Robot*> get_registered_robots(){ return registered_robots; }
};
