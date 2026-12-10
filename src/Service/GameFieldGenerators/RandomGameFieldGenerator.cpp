#include "../../include/Service/GameFieldGenerators/RandomGameFieldGenerator.h"
#include "../../include/Models/Robot.h"
#include "../../include/Service/RobotDataManipulator.h"

#include <random>
#include <vector>
#include <queue>
#include <algorithm>

std::string RandomGameFieldGenerator::get_random_ability_to_learn(){
  static std::random_device rd;
  static std::mt19937 gen(rd());
  static const std::vector<std::string> abilities = {AiController::HEAL_ABILITY_NAME, AiController::TELEPORT_ABILITY_NAME};
  std::uniform_int_distribution<size_t> dist(0, abilities.size() - 1);
  return abilities[dist(gen)];
}

EffectStatus* RandomGameFieldGenerator::get_random_status_effect(){
  static std::random_device rd;
  static std::mt19937 gen(rd());

  std::uniform_int_distribution<int> type_dist(0, 3);
  std::uniform_int_distribution<int> turns_dist(1, 3);
  std::uniform_int_distribution<int> shield_dist(10, 50);

  int choice = type_dist(gen);

  switch (choice) {
    case 0:
      return new Overheat(turns_dist(gen));
    case 1:
      return new Overload();
    case 2:
      return new Shield(shield_dist(gen));
    case 3:
      return new Slowed(turns_dist(gen));
    default:
      return new Shield(20);
  }
}

AiController::Behavior RandomGameFieldGenerator::get_random_ai_behavior(){
  static std::random_device rd;
  static std::mt19937 gen(rd());

  std::discrete_distribution<int> type_dist({7, 2, 1});

  int choice = type_dist(gen);
  switch (choice) {
    case 0:
      return AiController::Behavior::aggressive;
    case 1:
      return AiController::Behavior::defensive;
    case 2:
      return AiController::Behavior::supportive;
    default:
      return AiController::Behavior::aggressive;
  }
}

bool RandomGameFieldGenerator::is_field_connected(const std::vector<bool>& field, int width, int height) {
  int start_x = -1;
  int start_y = -1;
  int total_passable = 0;

  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      if (field[y * width + x]) {
        total_passable++;
        if (start_x == -1) {
          start_x = x;
          start_y = y;
        }
      }
    }
  }

  if (total_passable == 0) return false;
  if (start_x == -1) return false;

  std::vector<bool> visited(width * height, false);
  std::queue<std::pair<int, int>> q;

  q.push({start_x, start_y});
  visited[start_y * width + start_x] = true;
  int visited_count = 1;

  int dx[] = {0, 0, 1, -1};
  int dy[] = {1, -1, 0, 0};

  while (!q.empty()) {
    auto [cx, cy] = q.front();
    q.pop();

    for (int i = 0; i < 4; i++) {
      int nx = cx + dx[i];
      int ny = cy + dy[i];

      if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
        int idx = ny * width + nx;
        if (field[idx] && !visited[idx]) {
          visited[idx] = true;
          q.push({nx, ny});
          visited_count++;
        }
      }
    }
  }

  return visited_count == total_passable;
}

void RandomGameFieldGenerator::setup_enemy(Robot* enemy, int enemy_level){
  if (enemy_level > 1){
    enemy->set_level(enemy_level);
    enemy->set_health(enemy->get_max_health());
  }
  enemy->get_data_manipulator()->learn_ability(get_random_ability_to_learn());
}

GameField* RandomGameFieldGenerator::generate(int level) {
  controllers.clear();
  if (level < 1){
    level = 1;
  }

  std::random_device rd;
  unsigned long true_random_seed = rd();
  
  std::uniform_int_distribution<int> size_dist(GameField::MIN_SIDE_SIZE, GameField::MAX_SIDE_SIZE);
  std::mt19937 rng(true_random_seed);

  int width = size_dist(rng);
  int height = size_dist(rng);

  double status_chance = std::min(0.75, EFFECT_STATUS_ON_CELL + (level - 1) * 0.08);
  double second_status_chance = std::min(0.40, EFFECT_STATUSES_ON_CELL + (level - 1) * 0.05);

  std::bernoulli_distribution dist(PASSABLE_CELL_CHANCE);
  std::bernoulli_distribution effect_dist(status_chance);
  std::bernoulli_distribution second_effect_dist(second_status_chance);

  std::bernoulli_distribution enemy_dist(ENEMY_CHANCE);
  std::bernoulli_distribution ally_dist(ALLY_CHANCE);
  std::uniform_int_distribution<int> enemy_level_dist(level, level + 1);

  std::vector<bool> init_field;
  init_field.reserve(width * height);

  unsigned long current_seed = true_random_seed;
  
  int passable_cells_count;
  while (true) {
    passable_cells_count = 0;
    rng.seed(current_seed);
    init_field.clear();

    for (int i = 0; i < width * height; i++) {
      bool is_passable = dist(rng);
      passable_cells_count += is_passable;
      init_field.push_back(is_passable);
    }

    if (is_field_connected(init_field, width, height) && passable_cells_count >= 2) {
      break;
    }

    current_seed++;
  }

  GameField* field = new GameField(width, height, init_field);
  
  std::vector<GameField::Point> passable_cells;
  for (int y = 0; y < height; y++){
    for (int x = 0; x < width; x++){
      if (field->get_cell(x, y).is_passable()){
        passable_cells.push_back({x, y});
      }
    }
  }
  
  std::shuffle(passable_cells.begin(), passable_cells.end(), rng);

  Robot* player = new Robot(field, passable_cells[0], Team::Allies);
  controllers.push_back(new PlayerController(player));
  
  Robot* enemy = new Robot(field, passable_cells[1]);
  setup_enemy(enemy, level == 1 ? 1 : enemy_level_dist(rng));
  controllers.push_back(new AiController(enemy, get_random_ai_behavior()));

  for (size_t i = 2; i < passable_cells.size(); i++){
    GameField::Cell& cell = field->get_cell(passable_cells[i]);
    if (cell.is_occupied()){
      continue;
    }

    if (enemy_dist(rng)) {
      Robot* enemy = new Robot(field, passable_cells[i]);
      setup_enemy(enemy, level == 1 ? 1 : enemy_level_dist(rng));
      controllers.push_back(new AiController(enemy, get_random_ai_behavior()));
      continue;
    } else if (ally_dist(rng)) {
      Robot* ally = new Robot(field, passable_cells[i], Team::Allies);
      ally->get_data_manipulator()->learn_ability(get_random_ability_to_learn());
      controllers.push_back(new AiController(ally, get_random_ai_behavior()));
      continue;
    }
    if (effect_dist(rng)) {
      cell.add_status(get_random_status_effect());

      if (second_effect_dist(rng)) {
        cell.add_status(get_random_status_effect());
      }
    }
  }

  return field;
}
