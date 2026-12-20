#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "raylib.h"

const char* TITLE = "Conway's Game of Life";
const char* END_TITLE = "The End";

const int BLOCK_SIZE = 3;
const double UPDATE_INTERVAL_SECONDS = 0.1;

int WINDOW_WIDTH;
int WINDOW_HEIGHT;

int GRID_WIDTH;
int GRID_HEIGHT;

std::vector<std::vector<bool>> g_grid;
std::vector<std::vector<bool>> g_next_grid;

bool LoadGrid(const char* filename) {
  std::ifstream file(filename);

  if (!file.is_open()) {
    std::cerr << "Could not open file: " << filename << '\n';
    return false;
  }

  std::string line;
  int y = 0;

  while (std::getline(file, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }

    if (y >= GRID_HEIGHT) {
      std::cerr << "Input exceeds grid height of " << GRID_HEIGHT << " rows\n";
      return false;
    }

    if (line.empty()) {
      std::cerr << "Empty row at line " << y + 1 << '\n';
      return false;
    }

    if (line.size() > GRID_WIDTH) {
      std::cerr << "Row " << y + 1 << " exceeds grid width of " << GRID_WIDTH << " cells\n";
      return false;
    }

    for (int x = 0; x < line.size(); x++) {
      if (line[x] != '0' && line[x] != '1') {
        std::cerr << "Invalid character at row " << y + 1 << ", column " << x + 1 << '\n';
        return false;
      }

      g_grid[y][x] = line[x] == '1';
    }

    y++;
  }

  if (file.bad()) {
    std::cerr << "Error while reading file\n";
    return false;
  }

  if (y == 0) {
    std::cerr << "Input file is empty\n";
    return false;
  }

  std::cout << "Loaded " << y << " rows successfully\n";

  return true;
}

int CountNeighbors(int y, int x) {
  int count = 0;

  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      if (dy == 0 && dx == 0) {
        continue;
      }

      int ny = (y + dy + GRID_HEIGHT) % GRID_HEIGHT;
      int nx = (x + dx + GRID_WIDTH) % GRID_WIDTH;

      if (g_grid[ny][nx]) {
        count++;
      }
    }
  }

  return count;
}

void UpdateGrid() {
  for (int y = 0; y < GRID_HEIGHT; y++) {
    for (int x = 0; x < GRID_WIDTH; x++) {
      int neighbors = CountNeighbors(y, x);

      if (g_grid[y][x]) {
        g_next_grid[y][x] = (neighbors == 2 || neighbors == 3);
      } else {
        g_next_grid[y][x] = (neighbors == 3);
      }
    }
  }

  for (int y = 0; y < GRID_HEIGHT; y++) {
    for (int x = 0; x < GRID_WIDTH; x++) {
      g_grid[y][x] = g_next_grid[y][x];
    }
  }
}

bool IsGridEmpty() {
  for (int y = 0; y < GRID_HEIGHT; y++) {
    for (int x = 0; x < GRID_WIDTH; x++) {
      if (g_grid[y][x]) {
        return false;
      }
    }
  }

  return true;
}

int main(int argc, char* argv[]) {
  SetTraceLogLevel(LOG_NONE);
  if ((argc != 5 && argc != 6) || std::string(argv[1]) != "--file" ||
      std::string(argv[3]) != "--mode") {
    std::cerr << "Usage:\n"
              << "  cgl --file <filename> --mode fullscreen\n"
              << "  cgl --file <filename> --mode sized <width>x<height>\n";
    return 1;
  }

  std::string mode = argv[4];

  if (mode == "fullscreen") {
    if (argc != 5) {
      std::cerr << "Fullscreen mode does not require dimensions\n";
      return 1;
    }

    SetConfigFlags(FLAG_FULLSCREEN_MODE);
    InitWindow(0, 0, TITLE);
  } else if (mode == "sized") {
    if (argc != 6) {
      std::cerr << "Sized mode requires dimensions\n";
      return 1;
    }

    std::string dimensions = argv[5];
    size_t separator = dimensions.find('x');

    if (separator == std::string::npos || separator == 0 || separator == dimensions.size() - 1) {
      std::cerr << "Invalid dimensions. Use WIDTHxHEIGHT\n";
      return 1;
    }

    try {
      size_t width_pos;
      size_t height_pos;

      WINDOW_WIDTH = std::stoi(dimensions.substr(0, separator), &width_pos);
      WINDOW_HEIGHT = std::stoi(dimensions.substr(separator + 1), &height_pos);

      if (width_pos != separator || height_pos != dimensions.size() - separator - 1 ||
          WINDOW_WIDTH <= 0 || WINDOW_HEIGHT <= 0) {
        std::cerr << "Invalid dimensions\n";
        return 1;
      }
    } catch (...) {
      std::cerr << "Invalid dimensions. Use WIDTHxHEIGHT\n";
      return 1;
    }

    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, TITLE);
  } else {
    std::cerr << "Invalid mode. Use fullscreen or sized\n";
    return 1;
  }

  WINDOW_WIDTH = GetScreenWidth();
  WINDOW_HEIGHT = GetScreenHeight();

  GRID_WIDTH = WINDOW_WIDTH / BLOCK_SIZE;
  GRID_HEIGHT = WINDOW_HEIGHT / BLOCK_SIZE;

  g_grid.resize(GRID_HEIGHT, std::vector<bool>(GRID_WIDTH, false));
  g_next_grid.resize(GRID_HEIGHT, std::vector<bool>(GRID_WIDTH, false));

  if (!LoadGrid(argv[2])) {
    std::cerr << "Error: Could not load a valid grid\n";
    CloseWindow();
    return 1;
  }

  SetTargetFPS(60);

  double start_time = GetTime();
  double last_update = start_time;

  double last_mouse_activity = GetTime();

  bool simulation_ended = false;
  double end_start_time = 0.0;

  while (!WindowShouldClose() && !IsKeyPressed(KEY_Q)) {
    if (GetMouseDelta().x != 0 || GetMouseDelta().y != 0) {
      last_mouse_activity = GetTime();
      ShowCursor();
    }

    if (GetTime() - last_mouse_activity >= 1.0) {
      HideCursor();
    }

    double current_time = GetTime();
    double elapsed = current_time - start_time;

    if (elapsed >= 3.0 && !simulation_ended && current_time - last_update >= UPDATE_INTERVAL_SECONDS) {
      UpdateGrid();
      last_update = current_time;

      if (IsGridEmpty()) {
        simulation_ended = true;
        end_start_time = current_time;
      }
    }

    double end_elapsed = current_time - end_start_time;

    if (simulation_ended && end_elapsed >= 3.0) {
      break;
    }

    BeginDrawing();
    ClearBackground(BLACK);

    if (simulation_ended) {
      float alpha;

      if (end_elapsed < 1.0) {
        alpha = end_elapsed;
      } else if (end_elapsed < 2.0) {
        alpha = 1.0f;
      } else {
        alpha = 1.0f - (end_elapsed - 2.0f);
      }

      int font_size = 40;
      int text_width = MeasureText(END_TITLE, font_size);

      int pos_x = (WINDOW_WIDTH - text_width) / 2;
      int pos_y = (WINDOW_HEIGHT - font_size) / 2;

      DrawText(END_TITLE, pos_x, pos_y, font_size, Fade(WHITE, alpha));
    } else if (elapsed < 3.0) {
      float alpha = 1.0f;

      if (elapsed > 2.0) {
        alpha = 1.0f - (elapsed - 2.0f);
      }

      int font_size = 40;
      int text_width = MeasureText(TITLE, font_size);

      int pos_x = (WINDOW_WIDTH - text_width) / 2;
      int pos_y = (WINDOW_HEIGHT - font_size) / 2;

      DrawText(TITLE, pos_x, pos_y, font_size, Fade(WHITE, alpha));
    } else {
      for (int y = 0; y < GRID_HEIGHT; y++) {
        for (int x = 0; x < GRID_WIDTH; x++) {
          if (g_grid[y][x]) {
            DrawRectangle(x * BLOCK_SIZE, y * BLOCK_SIZE, BLOCK_SIZE, BLOCK_SIZE, WHITE);
          }
        }
      }
    }

    EndDrawing();
  }

  CloseWindow();
  return 0;
}
