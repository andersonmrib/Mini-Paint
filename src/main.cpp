#include "app.h"
#include "library.h"
#include <vector>

std::vector<RGB> framebuffer(WIDTH * HEIGHT, {255, 255, 255});
std::vector<int> buffer_texture(WIDTH * HEIGHT);

int main(int /*argc*/, char* /*argv*/[]){
  AppState app;
  if(!app_init(app)) return 1;
  app_run(app);
  app_shutdown(app);
  return 0;
}
