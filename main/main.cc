#include "main.h"
#include "backend.h"
#include "camera.h"
#include "glad/glad.h"
#include "glm/ext/matrix_clip_space.hpp"
#include "rendering_engine.h"
#include "spdlog/spdlog.h"
#include "stb_image/stb_image.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_oldnames.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>
#include <random>

#include <ft2build.h>
#include FT_FREETYPE_H

int main(int argc, char *argv[]) {
  // OpenGL and SDL3 Setup
  Backend::setup();

  // Start font system
  Backend::initialize_font_system();

  // ===============================================
  //
  //						   User program start
  //
  // ===============================================

  Camera *camera = new Camera(glm::vec3(1.0f, 8.0f, 30.0f));

  // ===============================================
  //
  //								Main loop start
  //
  // ===============================================

  SPDLOG_INFO("Entering main loop");
  bool running = true;

  // variables for deltaTime calculation and mouse position
  float deltaTime = 0.0f;
  float lastFrame = 0.0f;
  bool firstMouse = true;
  float lastX = 400, lastY = 300;

  int nbFrames = 0;
  int lastTime = 0;

  int frames_per_second = 0;

  // randomness
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_real_distribution<float> distrib(0.0f, 1.0f);

  while (running) {
    float currentFrame = static_cast<float>(SDL_GetTicks() / 1000.0f);
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;
    SDL_MouseMotionEvent mouseEvent;

    // Find frames per second
    nbFrames++;
    if (currentFrame - (float)lastTime >= 1.0f) {
      frames_per_second = nbFrames;
      nbFrames = 0;
      lastTime += 1.0f;
    }

    // ===============================================
    //
    //								Event loop
    //
    // ===============================================
    // TODO: separate object and ui text rendering

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) {
        running = false;
      } else if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
        int pixel_width = e.window.data1;
        int pixel_height = e.window.data2;
        glViewport(0, 0, pixel_width, pixel_height);
      } else if (e.type == SDL_EVENT_MOUSE_MOTION) {

        // Process camera mouse movement
        mouseEvent = e.motion;
        camera->ProcessMouseMovement(mouseEvent.xrel, -mouseEvent.yrel);
      }
    }

    SDL_SetWindowRelativeMouseMode(Backend::window, true);
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // keyboard input
    const bool *state = SDL_GetKeyboardState(nullptr);
    camera->ProcessKeyboard(state, deltaTime);

    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f), (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 0.1f,
        100.0f);
    glm::mat4 view = camera->GetViewMatrix();

    // Render text
    glEnable(GL_CULL_FACE);
    std::string camera_lookat_debug = std::format(
        "Camera lookat: ({:.2f}, {:.2f}, {:.2f}) - Camera position: "
        "({:.2f}, {:.2f}, {:.2f})",
        camera->Front.x, camera->Front.y, camera->Front.z, camera->Position.x,
        camera->Position.y, camera->Position.z);

    Backend::textRenderer.RenderText(camera_lookat_debug, 5.0f,
                                     static_cast<float>(WINDOW_HEIGHT) - 30.0f,
                                     0.4f, glm::vec3(0.0f, 0.0f, 0.0f));

    camera_lookat_debug = std::format("{:d}fps", frames_per_second);
    Backend::textRenderer.RenderText(camera_lookat_debug, 5.0f,
                                     static_cast<float>(WINDOW_HEIGHT) - 55.0f,
                                     0.4f, glm::vec3(0));
    glDisable(GL_CULL_FACE);

    SDL_GL_SwapWindow(Backend::window);
  }
  SPDLOG_INFO("Program exit");
  return 0;
}
