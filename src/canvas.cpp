#include "canvas.h"
#include <algorithm>
#include <cmath>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// stb_image already implemented in library.cpp; only declare here.
extern "C" unsigned char* stbi_load(const char*, int*, int*, int*, int);
extern "C" void stbi_image_free(void*);
extern "C" const char* stbi_failure_reason(void);

void apply_shape(ToolType tool, int sx, int sy, int cx, int cy, RGB color, int thickness){
  double dx = cx - sx, dy = cy - sy;
  int radius = (int)std::round(std::sqrt(dx * dx + dy * dy));
  if(tool == HOLLOW_RECTANGLE)      draw_rect_hollow(sx, sy, cx, cy, color);
  else if(tool == FILLED_RECTANGLE) draw_rect_filled(sx, sy, cx, cy, color);
  else if(tool == CIRCLE)           draw_circle_hollow(sx, sy, radius, color);
  else if(tool == FILLED_CIRCLE)    draw_circle_filled(sx, sy, radius, color);
  else if(tool == LINE)             draw_line_bresenham(sx, sy, cx, cy, color, thickness);
}

void apply_shape_constraint(ToolType tool, int sx, int sy, int& cx, int& cy){
  constexpr double PI = 3.14159265358979323846;
  if(tool == LINE){
    int dx = cx - sx, dy = cy - sy;
    if(dx == 0 && dy == 0) return;
    double angle = std::atan2((double)dy, (double)dx);
    double snap_step = PI / 4.0;
    double snapped = std::round(angle / snap_step) * snap_step;
    double len = std::sqrt((double)dx * dx + (double)dy * dy);
    cx = sx + (int)std::round(len * std::cos(snapped));
    cy = sy + (int)std::round(len * std::sin(snapped));
  } else if(tool == HOLLOW_RECTANGLE || tool == FILLED_RECTANGLE
         || tool == CIRCLE || tool == FILLED_CIRCLE){
    int dx = cx - sx, dy = cy - sy;
    int side = std::min(std::abs(dx), std::abs(dy));
    cx = sx + (dx >= 0 ? side : -side);
    cy = sy + (dy >= 0 ? side : -side);
  }
}

bool save_canvas(const char* filename){
  std::vector<unsigned char> data(WIDTH * HEIGHT * 3);
  for(int i = 0; i < WIDTH * HEIGHT; i++){
    data[i*3 + 0] = (unsigned char)framebuffer[i].r;
    data[i*3 + 1] = (unsigned char)framebuffer[i].g;
    data[i*3 + 2] = (unsigned char)framebuffer[i].b;
  }
  return stbi_write_png(filename, WIDTH, HEIGHT, 3, data.data(), WIDTH * 3) != 0;
}

bool load_canvas(const char* filename){
  int w = 0, h = 0, ch = 0;
  unsigned char* data = stbi_load(filename, &w, &h, &ch, 3);
  if(!data) return false;

  const int canvas_w = WIDTH;
  const int canvas_h = HEIGHT - CANVAS_TOP;
  double scale = std::min((double)canvas_w / w, (double)canvas_h / h);
  int dst_w = std::max(1, (int)std::round(w * scale));
  int dst_h = std::max(1, (int)std::round(h * scale));
  int dst_x = (canvas_w - dst_w) / 2;
  int dst_y = CANVAS_TOP + (canvas_h - dst_h) / 2;

  // Clear canvas area to white
  for(int y = CANVAS_TOP; y < HEIGHT; y++)
    for(int x = 0; x < WIDTH; x++)
      framebuffer[y * WIDTH + x] = {255, 255, 255};

  // Bilinear sampling
  auto pix = [&](int x, int y) -> RGB {
    int i = (y * w + x) * 3;
    return { data[i], data[i+1], data[i+2] };
  };

  for(int j = 0; j < dst_h; j++){
    double sy = (j + 0.5) / scale - 0.5;
    int y0 = (int)std::floor(sy);
    int y1 = y0 + 1;
    double ty = sy - y0;
    y0 = std::max(0, std::min(y0, h - 1));
    y1 = std::max(0, std::min(y1, h - 1));

    for(int i = 0; i < dst_w; i++){
      double sx = (i + 0.5) / scale - 0.5;
      int x0 = (int)std::floor(sx);
      int x1 = x0 + 1;
      double tx = sx - x0;
      x0 = std::max(0, std::min(x0, w - 1));
      x1 = std::max(0, std::min(x1, w - 1));

      RGB p00 = pix(x0, y0), p10 = pix(x1, y0);
      RGB p01 = pix(x0, y1), p11 = pix(x1, y1);

      auto lerp = [](int a, int b, double t){ return (int)std::round(a * (1.0 - t) + b * t); };
      int r = lerp(lerp(p00.r, p10.r, tx), lerp(p01.r, p11.r, tx), ty);
      int g = lerp(lerp(p00.g, p10.g, tx), lerp(p01.g, p11.g, tx), ty);
      int b = lerp(lerp(p00.b, p10.b, tx), lerp(p01.b, p11.b, tx), ty);

      framebuffer[(dst_y + j) * WIDTH + (dst_x + i)] = {r, g, b};
    }
  }

  stbi_image_free(data);
  return true;
}

void push_recent_color(std::vector<RGB>& list, RGB color, size_t max_size){
  for(auto it = list.begin(); it != list.end(); ++it){
    if(*it == color){ list.erase(it); break; }
  }
  list.insert(list.begin(), color);
  if(list.size() > max_size) list.pop_back();
}

// ===== History =====

void History::push(const std::vector<RGB>& fb){
  undo_stack.push_back(fb);
  if(undo_stack.size() > max_size) undo_stack.erase(undo_stack.begin());
  redo_stack.clear();
}

void History::undo(std::vector<RGB>& fb){
  if(undo_stack.empty()) return;
  redo_stack.push_back(fb);
  if(redo_stack.size() > max_size) redo_stack.erase(redo_stack.begin());
  fb = std::move(undo_stack.back());
  undo_stack.pop_back();
}

void History::redo(std::vector<RGB>& fb){
  if(redo_stack.empty()) return;
  undo_stack.push_back(fb);
  if(undo_stack.size() > max_size) undo_stack.erase(undo_stack.begin());
  fb = std::move(redo_stack.back());
  redo_stack.pop_back();
}

// ===== Smooth stroke (Apple/Samsung Notes-style) =====

static double clampd(double v, double lo, double hi){
  if(v < lo) return lo;
  if(v > hi) return hi;
  return v;
}

static StrokePoint catmull_rom_sample(const StrokePoint& p0, const StrokePoint& p1,
                                      const StrokePoint& p2, const StrokePoint& p3,
                                      double t){
  double t2 = t * t;
  double t3 = t2 * t;
  StrokePoint out;
  out.x = 0.5 * ((2.0 * p1.x)
               + (-p0.x + p2.x) * t
               + (2.0 * p0.x - 5.0 * p1.x + 4.0 * p2.x - p3.x) * t2
               + (-p0.x + 3.0 * p1.x - 3.0 * p2.x + p3.x) * t3);
  out.y = 0.5 * ((2.0 * p1.y)
               + (-p0.y + p2.y) * t
               + (2.0 * p0.y - 5.0 * p1.y + 4.0 * p2.y - p3.y) * t2
               + (-p0.y + 3.0 * p1.y - 3.0 * p2.y + p3.y) * t3);
  out.width = p1.width * (1.0 - t) + p2.width * t;
  return out;
}

void SmoothStroke::start(int x, int y, RGB c, int base, bool tapered_ends){
  points.clear();
  color = c;
  base_thickness = std::max(1, base);
  tapered = tapered_ends;
  active = true;
  double start_w = tapered ? std::max(1.0, base_thickness * 0.4) : base_thickness;
  points.push_back({(double)x, (double)y, start_w});
}

void SmoothStroke::add_point(int x, int y){
  if(!active || points.empty()) return;

  double dx = x - points.back().x;
  double dy = y - points.back().y;
  double dist = std::sqrt(dx * dx + dy * dy);
  if(dist < 1.0) return;

  double min_w = std::max(1.0, base_thickness * 0.5);
  double max_w = base_thickness * 1.6;
  double speed_t = clampd(dist / 25.0, 0.0, 1.0);
  double target_w = max_w + (min_w - max_w) * speed_t;
  double smoothed_w = points.back().width * 0.55 + target_w * 0.45;

  points.push_back({(double)x, (double)y, smoothed_w});
}

void SmoothStroke::finish(){
  if(!active) return;
  if(tapered && !points.empty()){
    auto last = points.back();
    last.width = std::max(1.0, base_thickness * 0.4);
    points.push_back(last);
  }
  active = false;
}

void SmoothStroke::clear(){
  points.clear();
  active = false;
}

void SmoothStroke::render() const {
  if(points.empty()) return;

  if(points.size() == 1){
    int r = std::max(1, (int)std::round(points[0].width / 2.0));
    draw_circle_filled((int)std::round(points[0].x), (int)std::round(points[0].y), r, color);
    return;
  }

  for(size_t i = 0; i + 1 < points.size(); i++){
    StrokePoint p1 = points[i];
    StrokePoint p2 = points[i + 1];
    StrokePoint p0 = (i > 0) ? points[i - 1] : p1;
    StrokePoint p3 = (i + 2 < points.size()) ? points[i + 2] : p2;

    double dx = p2.x - p1.x;
    double dy = p2.y - p1.y;
    double seg = std::sqrt(dx * dx + dy * dy);
    double avg_w = (p1.width + p2.width) * 0.5;
    double step_dist = std::max(0.5, avg_w * 0.25);
    int steps = std::max(2, (int)std::ceil(seg / step_dist));
    if(steps > 512) steps = 512;

    for(int s = 0; s <= steps; s++){
      double t = (double)s / steps;
      StrokePoint p = catmull_rom_sample(p0, p1, p2, p3, t);
      int r = std::max(1, (int)std::round(p.width / 2.0));
      draw_circle_filled((int)std::round(p.x), (int)std::round(p.y), r, color);
    }
  }
}
