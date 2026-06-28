#include "ui.h"
#include <algorithm>
#include <cmath>
#include <vector>

extern std::vector<RGB> framebuffer;

RGB colors[8] = {
  {0,0,0}, {255,255,255}, {255,0,0}, {0,255,0},
  {0,0,255}, {255,255,0}, {0,255,255}, {255,0,255}
};

int thicknesses[3] = {1, 5, 9};

static const int PREVIEW_X = 695;
static const int PREVIEW_Y = 12;
static const int PREVIEW_SIZE = 36;
static const int COLOR_PALETTE_X = 380;

static const char* tool_images[8] = {
  "images/pencil.png",
  "images/rect_hollow.png",
  "images/rect_filled.png",
  "images/circle.png",
  "images/circle_filled.png",
  "images/line.png",
  "images/eraser.png",
  "images/flood_fill.png"
};

// ===== HSV / RGB conversion =====

HSV rgb_to_hsv(RGB c){
  double r = c.r / 255.0, g = c.g / 255.0, b = c.b / 255.0;
  double cmax = std::max({r, g, b});
  double cmin = std::min({r, g, b});
  double d = cmax - cmin;
  HSV hsv{0, 0, cmax};
  if(cmax > 0) hsv.s = d / cmax;
  if(d > 0){
    if(cmax == r) hsv.h = 60.0 * std::fmod((g - b) / d, 6.0);
    else if(cmax == g) hsv.h = 60.0 * ((b - r) / d + 2.0);
    else hsv.h = 60.0 * ((r - g) / d + 4.0);
    if(hsv.h < 0) hsv.h += 360.0;
  }
  return hsv;
}

RGB hsv_to_rgb(HSV hsv){
  double c = hsv.v * hsv.s;
  double x = c * (1.0 - std::fabs(std::fmod(hsv.h / 60.0, 2.0) - 1.0));
  double m = hsv.v - c;
  double rp = 0, gp = 0, bp = 0;
  if(hsv.h < 60)       { rp = c; gp = x; }
  else if(hsv.h < 120) { rp = x; gp = c; }
  else if(hsv.h < 180) { gp = c; bp = x; }
  else if(hsv.h < 240) { gp = x; bp = c; }
  else if(hsv.h < 300) { rp = x; bp = c; }
  else                 { rp = c; bp = x; }
  return {
    (int)std::round((rp + m) * 255.0),
    (int)std::round((gp + m) * 255.0),
    (int)std::round((bp + m) * 255.0)
  };
}

// ===== Picker layout =====

static const int PICKER_X = 240;
static const int PICKER_Y = 120;
static const int PICKER_W = 320;
static const int PICKER_H = 410;
static const int SV_X = 250;
static const int SV_Y = 160;
static const int SV_SIZE = 256;
static const int HUE_X = 514;
static const int HUE_Y = 160;
static const int HUE_W = 24;
static const int CLOSE_X = PICKER_X + PICKER_W - 30;
static const int CLOSE_Y = PICKER_Y + 4;
static const int CLOSE_SIZE = 22;
static const int PV_X = 250;
static const int PV_Y = 426;
static const int PV_W = 60;
static const int PV_H = 40;
static const int RECENT_X = 250;
static const int RECENT_Y = 478;
static const int RECENT_SIZE = 26;
static const int RECENT_GAP = 4;
static const int RECENT_COUNT = 8;

// ===== Gradient caches =====

static std::vector<RGB> sv_cache;
static int cached_hue_int = -999;
static std::vector<RGB> hue_cache;
static bool hue_cache_built = false;

static void rebuild_sv_cache(double h){
  int hi = (int)std::round(h);
  if(hi == cached_hue_int) return;
  if(sv_cache.empty()) sv_cache.resize(SV_SIZE * SV_SIZE);
  for(int v = 0; v < SV_SIZE; v++){
    double V = 1.0 - v / 255.0;
    for(int s = 0; s < SV_SIZE; s++){
      double S = s / 255.0;
      sv_cache[v * SV_SIZE + s] = hsv_to_rgb({(double)hi, S, V});
    }
  }
  cached_hue_int = hi;
}

static void build_hue_cache_once(){
  if(hue_cache_built) return;
  hue_cache.resize(SV_SIZE);
  for(int i = 0; i < SV_SIZE; i++){
    double H = i / 255.0 * 360.0;
    if(H >= 360.0) H = 359.999;
    hue_cache[i] = hsv_to_rgb({H, 1.0, 1.0});
  }
  hue_cache_built = true;
}

// ===== Picker logic =====

void picker_open_sync(PickerState& p, RGB current_color){
  HSV hsv = rgb_to_hsv(current_color);
  if(hsv.s > 0.001) p.h = hsv.h;
  p.s = hsv.s;
  p.v = hsv.v;
  p.drag = -1;
  p.open = true;
}

bool point_in_picker(int x, int y){
  return x >= PICKER_X && x < PICKER_X + PICKER_W
      && y >= PICKER_Y && y < PICKER_Y + PICKER_H;
}

void picker_handle_click(int x, int y, PickerState& p, RGB& color, int& color_idx,
                         const std::vector<RGB>& recent){
  if(!p.open) return;

  if(x >= CLOSE_X && x < CLOSE_X + CLOSE_SIZE && y >= CLOSE_Y && y < CLOSE_Y + CLOSE_SIZE){
    p.open = false;
    p.drag = -1;
    return;
  }

  if(x >= SV_X && x < SV_X + SV_SIZE && y >= SV_Y && y < SV_Y + SV_SIZE){
    p.s = (x - SV_X) / 255.0;
    p.v = 1.0 - (y - SV_Y) / 255.0;
    color = hsv_to_rgb({p.h, p.s, p.v});
    color_idx = CUSTOM_COLOR_IDX;
    p.drag = 0;
    return;
  }

  if(x >= HUE_X && x < HUE_X + HUE_W && y >= HUE_Y && y < HUE_Y + SV_SIZE){
    p.h = (y - HUE_Y) / 255.0 * 360.0;
    if(p.h >= 360.0) p.h = 359.999;
    color = hsv_to_rgb({p.h, p.s, p.v});
    color_idx = CUSTOM_COLOR_IDX;
    p.drag = 1;
    return;
  }

  // Recent colors row
  for(int i = 0; i < (int)recent.size() && i < RECENT_COUNT; i++){
    int rx = RECENT_X + i * (RECENT_SIZE + RECENT_GAP);
    int ry = RECENT_Y;
    if(x >= rx && x < rx + RECENT_SIZE && y >= ry && y < ry + RECENT_SIZE){
      color = recent[i];
      color_idx = CUSTOM_COLOR_IDX;
      HSV hsv = rgb_to_hsv(color);
      if(hsv.s > 0.001) p.h = hsv.h;
      p.s = hsv.s;
      p.v = hsv.v;
      return;
    }
  }
}

void picker_handle_drag(int x, int y, PickerState& p, RGB& color, int& color_idx){
  if(!p.open || p.drag < 0) return;
  if(p.drag == 0){
    int sx = std::max(SV_X, std::min(SV_X + SV_SIZE - 1, x));
    int sy = std::max(SV_Y, std::min(SV_Y + SV_SIZE - 1, y));
    p.s = (sx - SV_X) / 255.0;
    p.v = 1.0 - (sy - SV_Y) / 255.0;
  } else if(p.drag == 1){
    int hy = std::max(HUE_Y, std::min(HUE_Y + SV_SIZE - 1, y));
    p.h = (hy - HUE_Y) / 255.0 * 360.0;
    if(p.h >= 360.0) p.h = 359.999;
  }
  color = hsv_to_rgb({p.h, p.s, p.v});
  color_idx = CUSTOM_COLOR_IDX;
}

void draw_picker(const PickerState& p, RGB current_color, const std::vector<RGB>& recent){
  if(!p.open) return;

  // Panel
  draw_rect_filled(PICKER_X, PICKER_Y, PICKER_X + PICKER_W - 1, PICKER_Y + PICKER_H - 1, {235, 235, 240});
  draw_rect_hollow(PICKER_X, PICKER_Y, PICKER_X + PICKER_W - 1, PICKER_Y + PICKER_H - 1, {0, 0, 0});
  draw_rect_hollow(PICKER_X + 1, PICKER_Y + 1, PICKER_X + PICKER_W - 2, PICKER_Y + PICKER_H - 2, {60, 60, 60});

  // Header bar
  draw_rect_filled(PICKER_X + 2, PICKER_Y + 2, PICKER_X + PICKER_W - 3, PICKER_Y + 28, {80, 110, 170});
  draw_line_bresenham(PICKER_X + 2, PICKER_Y + 28, PICKER_X + PICKER_W - 3, PICKER_Y + 28, {0, 0, 0});

  // Title decoration (no text renderer, so use color swatches as a "logo")
  int tx = PICKER_X + 10;
  int ty = PICKER_Y + 9;
  draw_rect_filled(tx,      ty, tx + 11, ty + 11, {220, 60, 60});
  draw_rect_filled(tx + 12, ty, tx + 23, ty + 11, {60, 200, 80});
  draw_rect_filled(tx + 24, ty, tx + 35, ty + 11, {60, 110, 220});
  draw_rect_hollow(tx,      ty, tx + 35, ty + 11, {0, 0, 0});
  draw_line_bresenham(tx + 11, ty, tx + 11, ty + 11, {0, 0, 0});
  draw_line_bresenham(tx + 23, ty, tx + 23, ty + 11, {0, 0, 0});

  // Close button
  draw_rect_filled(CLOSE_X, CLOSE_Y, CLOSE_X + CLOSE_SIZE - 1, CLOSE_Y + CLOSE_SIZE - 1, {200, 80, 80});
  draw_rect_hollow(CLOSE_X, CLOSE_Y, CLOSE_X + CLOSE_SIZE - 1, CLOSE_Y + CLOSE_SIZE - 1, {0, 0, 0});
  draw_line_bresenham(CLOSE_X + 6, CLOSE_Y + 6, CLOSE_X + CLOSE_SIZE - 7, CLOSE_Y + CLOSE_SIZE - 7, {255, 255, 255}, 2);
  draw_line_bresenham(CLOSE_X + CLOSE_SIZE - 7, CLOSE_Y + 6, CLOSE_X + 6, CLOSE_Y + CLOSE_SIZE - 7, {255, 255, 255}, 2);

  // SV gradient (direct framebuffer for performance)
  rebuild_sv_cache(p.h);
  for(int v = 0; v < SV_SIZE; v++){
    int row = (SV_Y + v) * WIDTH;
    for(int s = 0; s < SV_SIZE; s++){
      framebuffer[row + SV_X + s] = sv_cache[v * SV_SIZE + s];
    }
  }
  draw_rect_hollow(SV_X - 1, SV_Y - 1, SV_X + SV_SIZE, SV_Y + SV_SIZE, {0, 0, 0});

  // SV marker
  int mx = SV_X + (int)std::round(p.s * 255.0);
  int my = SV_Y + (int)std::round((1.0 - p.v) * 255.0);
  draw_circle_hollow(mx, my, 6, {0, 0, 0});
  draw_circle_hollow(mx, my, 5, {255, 255, 255});
  draw_circle_hollow(mx, my, 4, {0, 0, 0});

  // Hue gradient
  build_hue_cache_once();
  for(int i = 0; i < SV_SIZE; i++){
    int row = (HUE_Y + i) * WIDTH;
    RGB c = hue_cache[i];
    for(int x = 0; x < HUE_W; x++){
      framebuffer[row + HUE_X + x] = c;
    }
  }
  draw_rect_hollow(HUE_X - 1, HUE_Y - 1, HUE_X + HUE_W, HUE_Y + SV_SIZE, {0, 0, 0});

  // Hue arrows
  int hmy = HUE_Y + (int)std::round(p.h / 360.0 * 255.0);
  draw_line_bresenham(HUE_X - 7, hmy - 4, HUE_X - 2, hmy, {0, 0, 0}, 2);
  draw_line_bresenham(HUE_X - 7, hmy + 4, HUE_X - 2, hmy, {0, 0, 0}, 2);
  draw_line_bresenham(HUE_X + HUE_W + 6, hmy - 4, HUE_X + HUE_W + 1, hmy, {0, 0, 0}, 2);
  draw_line_bresenham(HUE_X + HUE_W + 6, hmy + 4, HUE_X + HUE_W + 1, hmy, {0, 0, 0}, 2);

  // Current color preview
  draw_rect_filled(PV_X, PV_Y, PV_X + PV_W, PV_Y + PV_H, current_color);
  draw_rect_hollow(PV_X, PV_Y, PV_X + PV_W, PV_Y + PV_H, {0, 0, 0});

  // RGB channel value bars (visual readout, no text)
  int bar_x = PV_X + PV_W + 16;
  int bar_y = PV_Y + 3;
  int bar_w_full = 210;
  int bar_h_each = 9;
  int bar_gap = 5;

  int by_r = bar_y;
  int by_g = bar_y + bar_h_each + bar_gap;
  int by_b = bar_y + 2 * (bar_h_each + bar_gap);

  draw_rect_filled(bar_x, by_r, bar_x + bar_w_full, by_r + bar_h_each, {245, 220, 220});
  draw_rect_filled(bar_x, by_r, bar_x + (current_color.r * bar_w_full) / 255, by_r + bar_h_each, {220, 0, 0});
  draw_rect_hollow(bar_x, by_r, bar_x + bar_w_full, by_r + bar_h_each, {0, 0, 0});

  draw_rect_filled(bar_x, by_g, bar_x + bar_w_full, by_g + bar_h_each, {220, 245, 220});
  draw_rect_filled(bar_x, by_g, bar_x + (current_color.g * bar_w_full) / 255, by_g + bar_h_each, {0, 170, 0});
  draw_rect_hollow(bar_x, by_g, bar_x + bar_w_full, by_g + bar_h_each, {0, 0, 0});

  draw_rect_filled(bar_x, by_b, bar_x + bar_w_full, by_b + bar_h_each, {220, 220, 245});
  draw_rect_filled(bar_x, by_b, bar_x + (current_color.b * bar_w_full) / 255, by_b + bar_h_each, {0, 0, 220});
  draw_rect_hollow(bar_x, by_b, bar_x + bar_w_full, by_b + bar_h_each, {0, 0, 0});

  // Recent colors row
  for(int i = 0; i < RECENT_COUNT; i++){
    int rx = RECENT_X + i * (RECENT_SIZE + RECENT_GAP);
    int ry = RECENT_Y;
    RGB swatch = (i < (int)recent.size()) ? recent[i] : RGB{245, 245, 250};
    draw_rect_filled(rx, ry, rx + RECENT_SIZE, ry + RECENT_SIZE, swatch);
    draw_rect_hollow(rx, ry, rx + RECENT_SIZE, ry + RECENT_SIZE, {0, 0, 0});
    if(i >= (int)recent.size()){
      draw_line_bresenham(rx + 4, ry + 4, rx + RECENT_SIZE - 4, ry + RECENT_SIZE - 4, {200, 200, 210});
    }
  }
}

// ===== Toolbar =====

static void draw_eyedropper_icon(int bx, int by){
  draw_line_bresenham(bx + 8, by + 28, bx + 26, by + 10, {0, 0, 0}, 2);
  draw_circle_hollow(bx + 22, by + 14, 5, {0, 0, 0});
  draw_circle_filled(bx + 22, by + 14, 2, {80, 80, 200});
}

void draw_ui(ToolType current_tool, int current_color_idx, int current_thickness, RGB current_color){
  draw_rect_filled(0, 0, WIDTH - 1, TOOLBAR_H - 1, {220, 220, 220});
  draw_line_bresenham(0, TOOLBAR_H - 1, WIDTH - 1, TOOLBAR_H - 1, {100, 100, 100});

  // Tools
  for(int i = 0; i < TOOL_COUNT; i++){
    int bx = 10 + i * 40;
    int by = 10;
    RGB bg = (current_tool == i) ? RGB{150,150,150} : RGB{240,240,240};
    draw_rect_filled(bx, by, bx + 35, by + 35, bg);
    draw_rect_hollow(bx, by, bx + 35, by + 35, {0, 0, 0});
    if(i == EYEDROPPER) draw_eyedropper_icon(bx, by);
    else draw_image(tool_images[i], bx + 2, by + 2);
  }

  // Thickness
  for(int i = 0; i < 3; i++){
    int bx = 10 + i * 40;
    int by = 55;
    RGB bg = (current_thickness == thicknesses[i]) ? RGB{150,150,150} : RGB{240,240,240};
    draw_rect_filled(bx, by, bx + 35, by + 35, bg);
    draw_rect_hollow(bx, by, bx + 35, by + 35, {0, 0, 0});
    draw_circle_filled(bx + 17, by + 17, thicknesses[i] / 2, {0, 0, 0});
  }

  // Color palette
  for(int i = 0; i < 8; i++){
    int cx = COLOR_PALETTE_X + (i % 4) * 45;
    int cy = 10 + (i / 4) * 45;
    draw_rect_filled(cx, cy, cx + 35, cy + 35, colors[i]);
    bool selected = (current_color_idx == i);
    RGB border = selected ? RGB{255, 0, 0} : RGB{0, 0, 0};
    if(selected && i == 2) border = {0, 0, 0};
    draw_rect_hollow(cx, cy, cx + 35, cy + 35, border);
    if(selected) draw_rect_hollow(cx + 1, cy + 1, cx + 34, cy + 34, border);
  }

  // 'New' button
  int nx = 600, ny = 10;
  draw_rect_filled(nx, ny, nx + 80, ny + 35, {240, 240, 240});
  draw_rect_hollow(nx, ny, nx + 80, ny + 35, {0, 0, 0});
  draw_image("images/new.png", nx + 8, ny + 4);

  // 'Save' button
  int sx = 600, sy = 55;
  draw_rect_filled(sx, sy, sx + 80, sy + 35, {240, 240, 240});
  draw_rect_hollow(sx, sy, sx + 80, sy + 35, {0, 0, 0});
  draw_image("images/save.png", sx + 8, sy + 4);

  // 'Open' button (below thickness row, procedural folder icon)
  int ox = 140, oy = 55;
  draw_rect_filled(ox, oy, ox + 80, oy + 35, {240, 240, 240});
  draw_rect_hollow(ox, oy, ox + 80, oy + 35, {0, 0, 0});
  // Folder icon centered in button
  int fx = ox + 24, fy = oy + 7;
  draw_rect_filled(fx, fy,     fx + 14, fy + 6,  {210, 170, 80});
  draw_rect_filled(fx, fy + 5, fx + 30, fy + 22, {235, 200, 110});
  draw_rect_hollow(fx, fy + 5, fx + 30, fy + 22, {80, 60, 20});
  draw_rect_hollow(fx, fy,     fx + 14, fy + 6,  {80, 60, 20});
  draw_line_bresenham(fx + 14, fy, fx + 18, fy + 5, {80, 60, 20});

  // Current color preview (click to open picker)
  draw_rect_filled(PREVIEW_X, PREVIEW_Y, PREVIEW_X + PREVIEW_SIZE, PREVIEW_Y + PREVIEW_SIZE, current_color);
  RGB preview_border = (current_color_idx == CUSTOM_COLOR_IDX) ? RGB{255, 0, 0} : RGB{0, 0, 0};
  draw_rect_hollow(PREVIEW_X, PREVIEW_Y, PREVIEW_X + PREVIEW_SIZE, PREVIEW_Y + PREVIEW_SIZE, preview_border);
  if(current_color_idx == CUSTOM_COLOR_IDX)
    draw_rect_hollow(PREVIEW_X + 1, PREVIEW_Y + 1, PREVIEW_X + PREVIEW_SIZE - 1, PREVIEW_Y + PREVIEW_SIZE - 1, preview_border);

  // "Open picker" hint button below preview
  int hint_x = PREVIEW_X;
  int hint_y = PREVIEW_Y + PREVIEW_SIZE + 4;
  draw_rect_filled(hint_x, hint_y, hint_x + PREVIEW_SIZE, hint_y + 12, {240, 240, 240});
  draw_rect_hollow(hint_x, hint_y, hint_x + PREVIEW_SIZE, hint_y + 12, {0, 0, 0});
  // 3 mini swatches as visual hint of "color picker"
  draw_rect_filled(hint_x + 4,  hint_y + 3, hint_x + 12, hint_y + 9, {220, 60, 60});
  draw_rect_filled(hint_x + 14, hint_y + 3, hint_x + 22, hint_y + 9, {60, 200, 80});
  draw_rect_filled(hint_x + 24, hint_y + 3, hint_x + 32, hint_y + 9, {60, 110, 220});
}

void ui_handle_click(int x, int y, ToolType& tool, int& color_idx, RGB& color, int& thickness,
                     bool& new_file, bool& save_file, bool& open_picker, bool& open_file){
  new_file = false;
  save_file = false;
  open_picker = false;
  open_file = false;

  for(int i = 0; i < TOOL_COUNT; i++){
    int bx = 10 + i * 40;
    if(x >= bx && x <= bx + 35 && y >= 10 && y <= 45) tool = (ToolType)i;
  }

  for(int i = 0; i < 8; i++){
    int cx = COLOR_PALETTE_X + (i % 4) * 45;
    int cy = 10 + (i / 4) * 45;
    if(x >= cx && x <= cx + 35 && y >= cy && y <= cy + 35){
      color_idx = i;
      color = colors[i];
    }
  }

  for(int i = 0; i < 3; i++){
    int bx = 10 + i * 40;
    if(x >= bx && x <= bx + 35 && y >= 55 && y <= 90) thickness = thicknesses[i];
  }

  if(x >= PREVIEW_X && x <= PREVIEW_X + PREVIEW_SIZE
     && y >= PREVIEW_Y && y <= PREVIEW_Y + PREVIEW_SIZE + 16){
    open_picker = true;
  }

  if(x >= 600 && x <= 680 && y >= 10 && y <= 45) new_file = true;
  if(x >= 600 && x <= 680 && y >= 55 && y <= 90) save_file = true;
  if(x >= 140 && x <= 220 && y >= 55 && y <= 90) open_file = true;
}
