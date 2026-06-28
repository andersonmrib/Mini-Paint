#pragma once
#include <SDL2/SDL.h>
#include "library.h"
#include "ui.h"
#include "canvas.h"

struct AppState {
  SDL_Window* window = nullptr;
  SDL_Renderer* renderer = nullptr;
  SDL_Texture* texture = nullptr;
  bool running = false;

  RGB bg_color = {255, 255, 255};
  ToolType current_tool = PENCIL;
  int current_color_idx = 0;
  int current_thickness = 1;
  RGB cur_color = {0, 0, 0};

  PickerState picker;

  bool drawing_shape = false;
  int start_x = 0;
  int start_y = 0;
  int cur_x = 0;
  int cur_y = 0;

  SmoothStroke stroke;
  History history;
  std::vector<RGB> recent_colors;
};

bool app_init(AppState& app);
void app_shutdown(AppState& app);
void app_run(AppState& app);
