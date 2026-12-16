#include <SDL2/SDL.h>
#include <cstdint>
#include <vector>
#pragma once

extern std::vector<unsigned char> ROMdata; // GBA ROM file
extern std::vector<uint8_t> EWRAM;         // External work RAM
extern std::vector<uint8_t> IWRAM;         // Internal Work RAM
extern std::vector<uint32_t> registers;    // CPU registers
extern uint32_t CPSR;                      // contains settings of CPU
extern std::vector<uint8_t> PaletteRAM;    // contains pixel colors
extern std::vector<uint8_t> MMIO; // memory mapped IO - used to control hardware
extern std::vector<uint8_t> VRAM; // video RAM
extern std::vector<uint8_t>
    OAM; // object attribute memory - controls video sprites
extern std::vector<uint8_t> BIOS; // basic input output system
extern std::vector<uint8_t> SRAM; // static RAM - used to save data
extern SDL_Window *window;        // window for SDL
