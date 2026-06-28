#include "library.h"
#include <vector>
#include <queue>
#include <utility>
#include <cstdlib>
#include <algorithm>
#include <unordered_map>
#include <string>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STBI_ONLY_JPEG
#include "stb_image.h"

using namespace std;

extern const int WIDTH;
extern const int HEIGHT;
extern vector<RGB> framebuffer;
extern vector<int> buffer_texture;

void refresh(){
  for(int i=0; i<WIDTH * HEIGHT; i++)
    buffer_texture[i] = (255 << 24) | (framebuffer[i].r << 16) | (framebuffer[i].g << 8) | framebuffer[i].b;
}

bool isInside(int x, int y){
  return (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT);
}

void put_pixel(int x, int y, RGB color){
  if(isInside(x, y))
    framebuffer[y * WIDTH + x] = color;
}

RGB get_pixel(int x, int y){
  if(isInside(x, y))
    return framebuffer[y * WIDTH + x];
  return {255, 255, 255};
}

void draw_line_bresenham(int x1, int y1, int x2, int y2, RGB color, int thickness){
  int dx = abs(x2 - x1), dy = abs(y2 - y1);
  int sx = (x1 < x2) ? 1 : -1;
  int sy = (y1 < y2) ? 1 : -1;
  int cur_p = (dx > dy ? dx : -dy) / 2;
  int x = x1, y = y1;

  while(true){
    if (thickness <= 1) put_pixel(x, y, color);
    else draw_circle_filled(x, y, thickness / 2, color);

    if(x == x2 && y == y2) break;
    int older_p = cur_p;
    if(older_p > -dx){
      cur_p -= dy;
      x += sx;
    }
    if(older_p < dy){
      cur_p += dx;
      y += sy;
    }
  }
}

void draw_rect_hollow(int x1, int y1, int x2, int y2, RGB color){
  draw_line_bresenham(x1, y1, x2, y1, color);
  draw_line_bresenham(x1, y2, x2, y2, color);
  draw_line_bresenham(x1, y1, x1, y2, color);
  draw_line_bresenham(x2, y1, x2, y2, color);
}

void draw_rect_filled(int x1, int y1, int x2, int y2, RGB color){
  int start_x = min(x1, x2), start_y = min(y1, y2);
  int end_x = max(x1, x2), end_y = max(y1, y2);
  for(int y=start_y; y<=end_y; y++)
    draw_line_bresenham(start_x, y, end_x, y, color);
}

void draw_circle_hollow(int xc, int yc, int r, RGB color){
  int x = 0;
  int y = r;
  int d = 1 - r;

  auto plot_octants = [&](int px, int py){
    put_pixel(xc + px, yc + py, color);
    put_pixel(xc - px, yc + py, color);
    put_pixel(xc - py, yc + px, color);
    put_pixel(xc - py, yc - px, color);
    put_pixel(xc - px, yc - py, color);
    put_pixel(xc + px, yc - py, color);
    put_pixel(xc + py, yc - px, color);
    put_pixel(xc + py, yc + px, color);
  };

  plot_octants(x, y);

  while(y > x){
    if(d < 0){
      d += (2 * x) + 3;
    } else {
      d += 2 * (x - y) + 5;
      y--;
    }
    x++;
    plot_octants(x, y);
  }
}

void draw_circle_filled(int xc, int yc, int r, RGB color){
  int x = 0;
  int y = r;
  int d = 1 - r;

  auto plot_lines = [&](int px, int py){
    draw_line_bresenham(xc - px, yc + py, xc + px, yc + py, color);
    draw_line_bresenham(xc - px, yc - py, xc + px, yc - py, color);
    draw_line_bresenham(xc - py, yc + px, xc + py, yc + px, color);
    draw_line_bresenham(xc - py, yc - px, xc + py, yc - px, color);
  };

  plot_lines(x, y);

  while(y > x){
    if(d < 0){
      d += (2 * x) + 3;
    } else {
      d += 2 * (x - y) + 5;
      y--;
    }
    x++;
    plot_lines(x, y);
  }
}

struct CachedImage {
  vector<RGB> pixels;
  vector<unsigned char> alpha;
  int w = 0, h = 0;
  bool valid = false;
};

static unordered_map<string, CachedImage> image_cache;

static const CachedImage& load_image(const char* path){
  auto it = image_cache.find(path);
  if(it != image_cache.end()) return it->second;

  CachedImage img;
  int channels = 0;
  unsigned char* data = stbi_load(path, &img.w, &img.h, &channels, 4);
  if(!data){
    cerr << "Failed to load image '" << path << "': " << stbi_failure_reason() << endl;
    image_cache[path] = img;
    return image_cache[path];
  }

  int n = img.w * img.h;
  img.pixels.resize(n);
  img.alpha.resize(n);
  for(int i = 0; i < n; i++){
    img.pixels[i] = { data[i*4 + 0], data[i*4 + 1], data[i*4 + 2] };
    img.alpha[i]  = data[i*4 + 3];
  }
  stbi_image_free(data);

  img.valid = true;
  image_cache[path] = std::move(img);
  return image_cache[path];
}

void draw_image(const char* path, int dest_x, int dest_y, RGB transparent){
  const CachedImage& img = load_image(path);
  if(!img.valid) return;

  for(int j = 0; j < img.h; j++){
    for(int i = 0; i < img.w; i++){
      int idx = j * img.w + i;
      if(img.alpha[idx] < 128) continue;
      RGB c = img.pixels[idx];
      if(c == transparent) continue;
      put_pixel(dest_x + i, dest_y + j, c);
    }
  }
}

void flood_fill_4(int start_x, int start_y, RGB fill_color){
  // Superior border as limit, then check screen position
  if (start_y < 100 || !isInside(start_x, start_y)) return;
  RGB target_color = get_pixel(start_x, start_y);
  if (target_color == fill_color) return;

  queue<pair<int, int>> q;
  q.push({start_x, start_y});
  put_pixel(start_x, start_y, fill_color);

  int dc[] = {0, 1, 0, -1};
  int dr[] = {1, 0, -1, 0};

  while(!q.empty()){
    auto [x, y] = q.front();
    q.pop();

    for(int d=0; d<4; d++) {
      int nx = x + dc[d];
      int ny = y + dr[d];
      if(ny >= 100 && isInside(nx, ny) && framebuffer[ny * WIDTH + nx] == target_color){
        put_pixel(nx, ny, fill_color);
        q.push({nx, ny});
      }
    }
  }
}