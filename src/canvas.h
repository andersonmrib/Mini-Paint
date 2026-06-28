#pragma once
#include "library.h"
#include "ui.h"
#include <vector>

struct StrokePoint {
  double x = 0;
  double y = 0;
  double width = 1;
};

struct SmoothStroke {
  std::vector<StrokePoint> points;
  RGB color = {0, 0, 0};
  double base_thickness = 3;
  bool tapered = true;
  bool active = false;

  void start(int x, int y, RGB c, int base, bool tapered_ends);
  void add_point(int x, int y);
  void finish();
  void render() const;
  void clear();
};

struct History {
  std::vector<std::vector<RGB>> undo_stack;
  std::vector<std::vector<RGB>> redo_stack;
  size_t max_size = 15;

  void push(const std::vector<RGB>& fb);
  bool can_undo() const { return !undo_stack.empty(); }
  bool can_redo() const { return !redo_stack.empty(); }
  void undo(std::vector<RGB>& fb);
  void redo(std::vector<RGB>& fb);
};

void apply_shape(ToolType tool, int sx, int sy, int cx, int cy, RGB color, int thickness);
void apply_shape_constraint(ToolType tool, int sx, int sy, int& cx, int& cy);
bool save_canvas(const char* filename);
bool load_canvas(const char* filename);
void push_recent_color(std::vector<RGB>& list, RGB color, size_t max_size = 8);
