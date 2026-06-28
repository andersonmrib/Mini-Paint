#include "app.h"
#include "events.h"
#include "canvas.h"
#include <iostream>

bool app_init(AppState& app){
  if(SDL_Init(SDL_INIT_VIDEO) != 0){
    std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
    return false;
  }
  app.window = SDL_CreateWindow("Mini Paint", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                WIDTH, HEIGHT, 0);
  if(!app.window){ std::cerr << "CreateWindow: " << SDL_GetError() << std::endl; return false; }
  app.renderer = SDL_CreateRenderer(app.window, -1, SDL_RENDERER_ACCELERATED);
  if(!app.renderer){ std::cerr << "CreateRenderer: " << SDL_GetError() << std::endl; return false; }
  app.texture = SDL_CreateTexture(app.renderer, SDL_PIXELFORMAT_ARGB8888,
                                  SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
  if(!app.texture){ std::cerr << "CreateTexture: " << SDL_GetError() << std::endl; return false; }

  app.running = true;
  app.current_thickness = thicknesses[0];
  app.cur_color = colors[app.current_color_idx];
  return true;
}

void app_shutdown(AppState& app){
  if(app.texture)  SDL_DestroyTexture(app.texture);
  if(app.renderer) SDL_DestroyRenderer(app.renderer);
  if(app.window)   SDL_DestroyWindow(app.window);
  SDL_Quit();
}

static void render_frame(AppState& app){
  std::vector<RGB> backup = framebuffer;

  bool shape_preview = app.drawing_shape
                       && app.current_tool != PENCIL
                       && app.current_tool != ERASER
                       && app.current_tool != FLOOD_FILL
                       && app.current_tool != EYEDROPPER;

  if(shape_preview){
    int cx = app.cur_x, cy = app.cur_y;
    if(SDL_GetModState() & KMOD_SHIFT)
      apply_shape_constraint(app.current_tool, app.start_x, app.start_y, cx, cy);
    apply_shape(app.current_tool, app.start_x, app.start_y, cx, cy,
                app.cur_color, app.current_thickness);
  }

  if(app.stroke.active && !app.stroke.points.empty()){
    app.stroke.render();
  }

  draw_ui(app.current_tool, app.current_color_idx, app.current_thickness, app.cur_color);
  draw_picker(app.picker, app.cur_color, app.recent_colors);

  refresh();
  framebuffer = backup;

  SDL_UpdateTexture(app.texture, nullptr, buffer_texture.data(), WIDTH * sizeof(int));
  SDL_RenderClear(app.renderer);
  SDL_RenderCopy(app.renderer, app.texture, nullptr, nullptr);
  SDL_RenderPresent(app.renderer);
}

void app_run(AppState& app){
  SDL_Event event;
  while(app.running){
    while(SDL_PollEvent(&event)){
      handle_event(app, event);
    }
    render_frame(app);
    SDL_Delay(16);
  }
}
