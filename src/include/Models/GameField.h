#pragma once

#include <stdexcept>
#include <vector>

class EffectStatus;
class Robot;

class GameField{
  const int x_side_size;
  const int y_side_size;

  public:
    static constexpr int MAX_SIDE_SIZE = 30;
    static constexpr int MIN_SIDE_SIZE = 5;
    struct Point{
      int x = 0;
      int y = 0;
    };

    class Cell {
      private:
        static constexpr int MAX_STATUS_EFFECTS_ON_CELL = 2;
        Robot* robot = nullptr;
        std::vector<EffectStatus*> statuses;
        const bool passable;
      
      public:
        Cell();
        Cell(bool passable);
        ~Cell();

        // Getters
        bool is_passable() const { return passable; }
        bool is_occupied() const { return robot != nullptr; }
        Robot* get_robot() const { return robot; }
        std::vector<EffectStatus*> get_statuses() { return statuses; }

        // Setters
        void place_robot(Robot* robot);

        // Logic
        void remove_robot();
        void add_status(EffectStatus* status);
        void remove_random_status();
    };

  private:
    // y * x_side_size + x instead of [y][x]
    std::vector<Cell> field;

  public:
    GameField(int x_side_size, int y_side_size, const std::vector<bool>& initField);
    GameField(int x_side_size, int y_side_size);

    // Getters
    int get_x_size() const { return x_side_size; }
    int get_y_size() const { return y_side_size; }
    Cell& get_cell(int x, int y);
    Cell& get_cell(const Point point);

    // Static
    static int get_distance(const Point& point1, const Point& point2);
};
