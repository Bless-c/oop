#include "../../include/Service/Controllers/Controller.h"

Controller::Controller(Robot* bot){
  if (bot == nullptr || !bot->is_alive()){
    throw std::invalid_argument("Bot cannot be nullptr or dead");
  }
  this->bot = bot;
  this->gamefield = bot->get_gamefield();
}

Controller::~Controller(){
  if (!bot->is_detached()){
    bot->detach();
  }
}

void Controller::prepare_for_next_turn(){
  bot->prepare_for_next_turn();
}
