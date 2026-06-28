#pragma once

#include <vector>

const int WIDTH = 800;
const int HEIGHT = 600;

struct RGB{
  int r, g, b;
  bool operator==(const RGB& o) const { return r == o.r && g == o.g && b == o.b; }
  bool operator!=(const RGB& o) const { return !(*this == o); }
};

void refresh();
bool isInside(int x, int y);
void put_pixel(int x, int y, RGB color);
RGB get_pixel(int x, int y);
void draw_line_bresenham(int x1, int y1, int x2, int y2, RGB color, int thickness = 1);
void draw_rect_hollow(int x1, int y1, int x2, int y2, RGB color);
void draw_rect_filled(int x1, int y1, int x2, int y2, RGB color);
void draw_circle_hollow(int xc, int yc, int r, RGB color);
void draw_circle_filled(int xc, int yc, int r, RGB color);
void flood_fill_4(int start_x, int start_y, RGB fill_color);
void draw_image(const char* path, int dest_x, int dest_y, RGB transparent = {255, 0, 255});

extern std::vector<RGB> framebuffer;
extern std::vector<int> buffer_texture;