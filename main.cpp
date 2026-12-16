#include "functions.h"
#include "memory.h"
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <streambuf>
#include <string>
#include <sys/types.h>
#include <vector>

std::vector<unsigned char> ROMdata;
std::vector<uint8_t> EWRAM(256 * 1024, 0);
std::vector<uint8_t> IWRAM(32 * 1024, 0);
std::vector<uint32_t> registers(16, 0);
uint32_t CPSR = 0;
std::vector<uint8_t> PaletteRAM(1024, 0);
std::vector<uint8_t> MMIO(1024, 0);
std::vector<uint8_t> VRAM(1024 * 96, 0);
std::vector<uint8_t> OAM(1024, 0);
std::vector<uint8_t> BIOS(1024 * 16, 0);
std::vector<uint8_t> SRAM(1024 * 32, 0);
SDL_Window *window = nullptr;

struct nullbuf : std::streambuf {
  int overflow(int c) override { return c; }
};
nullbuf buffer;

int main(int argc, char *argv[]) {
  std::string s;
  std::cout << "Path to ROM File:" << std::endl;
  getline(std::cin, s);
  if (s.empty())
    s = "FR.gba";

  std::ifstream file(s, std::ios::binary);
  checkROM(file);
  getROMdata(file, s);

  registers[15] = 0x08000000; // registers[15] is the program counter(P.C.)
                              // registers[13] is Stack pointer(S.P)
                              // registers[14] is link register(L.R.)
  bool stopped = false;
  int limit = 1000000;

  SDLinit();

  if (argc > 1)
    limit = std::stoi(argv[1]);
  if (argc > 2 && std::string(argv[2]) == "q") {
    std::cout.rdbuf(&buffer);
  }
  for (int i = 0; i < limit; i++) {
    if (i != 0 && i % 10 == 0) {
      uint8_t v = readWord(0x04000006); // current VCOUNT byte
      writeWord(0x04000006, (v + 1) % 228);
    }
    for (int t = 0; t < 4; t++) {
      uint32_t base = 0x04000100 + t * 4;
      uint16_t ctrl = readHalf(base + 2);  // timer control
      if (ctrl & 0x80) {                   // bit 7 = timer enabled
        uint16_t counter = readHalf(base); // timer counter
        writeHalf(base, (counter + 1) & 0xFFFF);
      }
    }
    if (!cpuStep()) {
      stopped = true;
      break;
    }
    if (!pollevent()) {
      SDLshutdown();
      stopped = true;
      break;
    }
  }
  if (!stopped)
    std::cerr << "step limit reached!" << std::endl;
  size_t vramCount = 0, oamCount = 0, palCount = 0;

  for (size_t i = 0; i < VRAM.size(); i++)
    if (VRAM[i] != 0)
      vramCount++;
  for (size_t i = 0; i < OAM.size(); i++)
    if (OAM[i] != 0)
      oamCount++;
  for (size_t i = 0; i < PaletteRAM.size(); i++)
    if (PaletteRAM[i] != 0)
      palCount++;
  std::cout << "VRAM non-zero bytes: " << vramCount << std::endl;
  std::cout << "OAM non-zero bytes: " << oamCount << std::endl;
  std::cout << "PaletteRAM non-zero bytes: " << palCount << std::endl;
  for (int i = 0; i < 4; i++) {
    uint16_t color = readHalf(0x05000000 + i * 2);
    std::cout << "palette[" << i << "] = 0x" << std::hex << std::setw(4)
              << std::setfill('0') << color << std::dec << std::endl;
  }
  std::cerr << std::hex << std::setfill('0') << std::setw(8)
            << +readHalf(0x04000000) << "\n";
  std::cerr << std::hex << std::setfill('0') << std::setw(8)
            << +readHalf(0x04000004) << "\n";
  std::cerr << std::hex << std::setfill('0') << std::setw(8) << +registers[15]
            << "\n";

  return 0;
}
