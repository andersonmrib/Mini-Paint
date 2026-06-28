#include "events.h"
#include "canvas.h"
#include "platform.h"
#include <algorithm>
#include <iostream>

static void try_load_image(AppState& app, const char* path){
  app.history.push(framebuffer);
  if(load_canvas(path))
    std::cout << "Loaded: " << path << std::endl;
  else
    std::cerr << "Failed to load: " << path << std::endl;
}

static void open_via_dialog(AppState& app){
  char path[1024];
  if(open_file_dialog(path, sizeof(path)))
    try_load_image(app, path);
}

static void handle_mouse_down(AppState& app, int x, int y){
  if(app.picker.open){
    if(point_in_picker(x, y))
      picker_handle_click(x, y, app.picker, app.cur_color, app.current_color_idx, app.recent_colors);
    else {
      app.picker.open = false;
      app.picker.drag = -1;
    }
    return;
  }

  if(y < CANVAS_TOP){
    bool new_file, save_file, open_picker, open_file;
    ui_handle_click(x, y, app.current_tool, app.current_color_idx, app.cur_color, app.current_thickness,
                    new_file, save_file, open_picker, open_file);

    if(open_picker) picker_open_sync(app.picker, app.cur_color);
    if(new_file){
      app.history.push(framebuffer);
      framebuffer.assign(WIDTH * HEIGHT, app.bg_color);
    }
    if(save_file){
      if(save_canvas("sketch.png")) std::cout << "Image saved! (sketch.png)" << std::endl;
      else std::cerr << "Save failed." << std::endl;
    }
    if(open_file) open_via_dialog(app);
    return;
  }

  int cy = std::max(CANVAS_TOP, y);

  switch(app.current_tool){
    case EYEDROPPER:
      app.cur_color = get_pixel(x, cy);
      app.current_color_idx = CUSTOM_COLOR_IDX;
      break;
    case FLOOD_FILL:
      app.history.push(framebuffer);
      flood_fill_4(x, cy, app.cur_color);
      push_recent_color(app.recent_colors, app.cur_color);
      break;
    case PENCIL:
      app.stroke.start(x, cy, app.cur_color, app.current_thickness, true);
      break;
    case ERASER:
      app.stroke.start(x, cy, app.bg_color, app.current_thickness * 2, false);
      break;
    default:
      app.drawing_shape = true;
      app.start_x = x;
      app.start_y = cy;
      app.cur_x = x;
      app.cur_y = cy;
      break;
  }
}

static void handle_mouse_up(AppState& app){
  app.picker.drag = -1;

  if(app.stroke.active){
    app.history.push(framebuffer);
    app.stroke.finish();
    app.stroke.render();
    bool was_pencil = (app.current_tool == PENCIL);
    app.stroke.clear();
    if(was_pencil) push_recent_color(app.recent_colors, app.cur_color);
  }

  if(app.drawing_shape){
    app.history.push(framebuffer);
    app.drawing_shape = false;
    int cx = app.cur_x, cy = app.cur_y;
    if(SDL_GetModState() & KMOD_SHIFT)
      apply_shape_constraint(app.current_tool, app.start_x, app.start_y, cx, cy);
    apply_shape(app.current_tool, app.start_x, app.start_y, cx, cy,
                app.cur_color, app.current_thickness);
    push_recent_color(app.recent_colors, app.cur_color);
  }
}

static void handle_mouse_motion(AppState& app, int x, int y){
  if(app.picker.open && app.picker.drag >= 0){
    picker_handle_drag(x, y, app.picker, app.cur_color, app.current_color_idx);
    return;
  }

  int cy = std::max(CANVAS_TOP, y);
  if(app.stroke.active){
    app.stroke.add_point(x, cy);
  } else if(app.drawing_shape){
    app.cur_x = x;
    app.cur_y = cy;
  }
}

static void handle_key_down(AppState& app, SDL_Keycode sym, Uint16 mod){
  bool ctrl  = (mod & KMOD_CTRL)  != 0;
  bool shift = (mod & KMOD_SHIFT) != 0;

  if(app.picker.open){
    if(sym == SDLK_ESCAPE){
      app.picker.open = false;
      app.picker.drag = -1;
    }
    return;
  }

  if(ctrl){
    if(sym == SDLK_z){
      if(shift) app.history.redo(framebuffer);
      else      app.history.undo(framebuffer);
    } else if(sym == SDLK_y){
      app.history.redo(framebuffer);
    } else if(sym == SDLK_s){
      if(save_canvas("sketch.png")) std::cout << "Saved sketch.png" << std::endl;
    } else if(sym == SDLK_n){
      app.history.push(framebuffer);
      framebuffer.assign(WIDTH * HEIGHT, app.bg_color);
    } else if(sym == SDLK_o){
      open_via_dialog(app);
    }
    return;
  }

  switch(sym){
    case SDLK_b: app.current_tool = PENCIL;           break;
    case SDLK_e: app.current_tool = ERASER;           break;
    case SDLK_r: app.current_tool = HOLLOW_RECTANGLE; break;
    case SDLK_t: app.current_tool = FILLED_RECTANGLE; break;
    case SDLK_o: app.current_tool = CIRCLE;           break;
    case SDLK_p: app.current_tool = FILLED_CIRCLE;    break;
    case SDLK_l: app.current_tool = LINE;             break;
    case SDLK_f: app.current_tool = FLOOD_FILL;       break;
    case SDLK_i: app.current_tool = EYEDROPPER;       break;
    default: break;
  }
}

void handle_event(AppState& app, const SDL_Event& event){
  if(event.type == SDL_QUIT){
    app.running = false;
  }
  else if(event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT){
    handle_mouse_down(app, event.button.x, event.button.y);
  }
  else if(event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT){
    handle_mouse_up(app);
  }
  else if(event.type == SDL_MOUSEMOTION){
    handle_mouse_motion(app, event.motion.x, event.motion.y);
  }
  else if(event.type == SDL_KEYDOWN){
    handle_key_down(app, event.key.keysym.sym, event.key.keysym.mod);
  }
  else if(event.type == SDL_DROPFILE){
    char* path = event.drop.file;
    if(path){
      try_load_image(app, path);
      SDL_free(path);
    }
  }
}
