#include <cstdint>
#include <vector>
#pragma once

using namespace std;

extern vector<unsigned char> ROMdata; // GBA ROM file
extern vector<uint8_t> EWRAM;         // External work RAM
extern vector<uint8_t> IWRAM;         // Internal Work RAM
extern vector<uint32_t> registers;    // CPU registers
extern uint32_t CPSR;                 // contains settings of CPU
extern vector<uint8_t> PaletteRAM;    // contains pixel colors
extern vector<uint8_t> MMIO; // memory mapped IO - used to control hardware
extern vector<uint8_t> VRAM; // video RAM
extern vector<uint8_t> OAM;  // object attribute memory - controls video sprites
extern vector<uint8_t> BIOS; // basic input output system
extern vector<uint8_t> SRAM; // static RAM - used to save data
