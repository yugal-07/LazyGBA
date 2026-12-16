#include "functions.h"
#include "memory.h"
#include <SDL2/SDL.h>
#include <cstdint>
#include <iostream>

bool pollevent() {
  SDL_Event evt;
  SDL_PollEvent(&evt);
  if (evt.type == SDL_QUIT)
    return false;
  if (evt.type == SDL_KEYDOWN) {
    switch (evt.key.keysym.sym) {
    case SDLK_ESCAPE:
      return 0;
    }
  }
  return 1;
}

void SDLshutdown() {
  SDL_DestroyWindow(window);
  SDL_Quit();
}
void drawSurface(uint32_t *pixelBuffer, SDL_Surface *winSurface) {
  SDL_LockSurface(winSurface);
  uint32_t *dst = (uint32_t *)winSurface->pixels;
  for (int i = 0; i < 240 * 160; i++)
    dst[i] = pixelBuffer[i];
  SDL_UnlockSurface(winSurface);
}

void SDLinit() {
  // initialize SDL2
  if (SDL_Init(SDL_INIT_EVERYTHING) < 0) {
    std::cerr << "error initializing SDL" << std::endl;
    return;
  }
  // checking window
  window = SDL_CreateWindow("my window", 100, 100, 720, 480, SDL_WINDOW_SHOWN);
  if (!window) {
    std::cerr << "Failed to create a window! Error: " << SDL_GetError()
              << std::endl;
    return;
  }
  // render surfaces
  SDL_Surface *winSurface = SDL_GetWindowSurface(window);
  if (!winSurface) {
    std::cerr << "Error getting surface! Error: " << SDL_GetError()
              << std::endl;
    return;
  }
  uint32_t pixelBuffer[240 * 160];
  for (auto &px : pixelBuffer)
    px = 0x00800080;
  drawSurface(pixelBuffer, winSurface);
  SDL_UpdateWindowSurface(window);
}
