#pragma once
#include "library.h"

enum ToolType {
  PENCIL,
  HOLLOW_RECTANGLE,
  FILLED_RECTANGLE,
  CIRCLE,
  FILLED_CIRCLE,
  LINE,
  ERASER,
  FLOOD_FILL,
  EYEDROPPER
};

constexpr int TOOL_COUNT = 9;
constexpr int CUSTOM_COLOR_IDX = -1;
constexpr int TOOLBAR_H = 100;
constexpr int CANVAS_TOP = 100;

extern RGB colors[8];
extern int thicknesses[3];

struct HSV { double h, s, v; };
HSV rgb_to_hsv(RGB c);
RGB hsv_to_rgb(HSV c);

struct PickerState {
  bool open = false;
  double h = 0;
  double s = 1;
  double v = 1;
  int drag = -1;
};

void picker_open_sync(PickerState& p, RGB current_color);
bool point_in_picker(int x, int y);
void picker_handle_click(int x, int y, PickerState& p, RGB& color, int& color_idx,
                         const std::vector<RGB>& recent);
void picker_handle_drag(int x, int y, PickerState& p, RGB& color, int& color_idx);
void draw_picker(const PickerState& p, RGB current_color, const std::vector<RGB>& recent);

void draw_ui(ToolType current_tool, int current_color_idx, int current_thickness, RGB current_color);
void ui_handle_click(int x, int y, ToolType& tool, int& color_idx, RGB& color, int& thickness,
                     bool& new_file, bool& save_file, bool& open_picker, bool& open_file);
