#include "functions.h"
#include "memory.h"
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sys/types.h>
#include <vector>

uint8_t readByte(uint32_t addr) {
  if (addr >= 0x08000000 && addr < 0x08000000 + 0x2000000) {
    // it means the adress is inside ROM...
    if (addr - 0x08000000 < ROMdata.size())
      return ROMdata[addr - 0x08000000];
    else {
      return 0;
    }
  } else if (addr >= 0x02000000 && addr < 0x02000000 + EWRAM.size()) {
    // it means addr is inside EWRAM
    return EWRAM[addr - 0x02000000];
  } else if (addr >= 0x03000000 && addr < 0x03000000 + IWRAM.size()) {
    // it means addr is inside IWRAM
    return IWRAM[addr - 0x03000000];
  } else if (addr >= 0x05000000 && addr < 0x05000000 + PaletteRAM.size()) {
    // addr is inside Palette RAM
    return PaletteRAM[addr - 0x05000000];
  } else if (addr >= 0x04000000 && addr < 0x04000000 + MMIO.size()) {
    // addr is inside Memory Map I/O
    return MMIO[addr - 0x04000000];
  } else if (addr >= 0x06000000 && addr < 0x06000000 + VRAM.size()) {
    // addr is inside VRAM
    return VRAM[addr - 0x06000000];
  } else if (addr >= 0x07000000 && addr < 0x07000000 + OAM.size()) {
    // addr is inside OAM - object attribute memory
    return OAM[addr - 0x07000000];
  } else if (addr >= 0x00000000 && addr < 0x00000000 + BIOS.size()) {
    // addr is inside BIOS
    return BIOS[addr - 0x00000000];
  } else if (addr >= 0x0e000000 && addr < 0x0e000000 + SRAM.size()) {
    // addr is inside SRAM - static RAM , used for saving rom data
    return SRAM[addr - 0x0e000000];
  } else {
    std::cerr << "error reading address 0x" << std::hex << std::setw(8)
              << std::setfill('0') << +addr << std::endl;
    return 0;
  }
}
void writeByte(uint32_t addr, uint8_t value) {
  if (addr >= 0x08000000 && addr < 0x08000000 + 0x2000000) {
    std::cerr << "cannot write ROM!" << std::endl;
  } else if (addr >= 0x02000000 && addr < 0x02000000 + EWRAM.size()) {
    EWRAM[addr - 0x02000000] = value; // EWRAM
  } else if (addr >= 0x03000000 && addr < 0x03000000 + IWRAM.size()) {
    IWRAM[addr - 0x03000000] = value; // IWRAM
  } else if (addr >= 0x05000000 && addr < 0x05000000 + PaletteRAM.size()) {
    PaletteRAM[addr - 0x05000000] = value; // Palette RAM
  } else if (addr >= 0x04000000 && addr < 0x04000000 + MMIO.size()) {
    MMIO[addr - 0x04000000] = value; // MMIO
  } else if (addr >= 0x06000000 && addr < 0x06000000 + VRAM.size()) {
    VRAM[addr - 0x06000000] = value; // VRAM
  } else if (addr >= 0x07000000 && addr < 0x07000000 + OAM.size()) {
    OAM[addr - 0x07000000] = value; //  OAM
  } else if (addr >= 0x00000000 && addr < 0x00000000 + BIOS.size()) {
    BIOS[addr - 0x00000000] = value; // BIOS
  } else if (addr >= 0x0e000000 && addr < 0x0e000000 + SRAM.size()) {
    SRAM[addr - 0x0e000000] = value; // SRAM
  } else {
    std::cerr << "error reading address 0x" << std::hex << std::setw(8)
              << std::setfill('0') << +addr << std::endl;
  }
}

uint32_t readWord(uint32_t addr) {
  uint8_t b1 = readByte(addr);
  uint8_t b2 = readByte(addr + 1);
  uint8_t b3 = readByte(addr + 2);
  uint8_t b4 = readByte(addr + 3);
  return (b1) | (b2) << (8) | (b3) << (16) | (b4) << (24);
}
void writeWord(uint32_t addr, uint32_t value) {
  writeByte(addr, value & 0x000000FF);
  writeByte(addr + 1, (value & 0x0000FF00) >> 8);
  writeByte(addr + 2, (value & 0x00FF0000) >> 16);
  writeByte(addr + 3, (value & 0xFF000000) >> 24);
  if ((addr == 0x040000DC) && ((value & 0x80000000)) >> 31)
    doDMA3();
}

uint16_t readHalf(uint32_t addr) {
  uint8_t b1 = readByte(addr);
  uint8_t b2 = readByte(addr + 1);
  return (b1) | (b2) << (8);
}
void writeHalf(uint32_t addr, uint16_t value) {
  writeByte(addr, value & 0x00FF);
  writeByte(addr + 1, (value & 0xFF00) >> 8);
  if ((addr == 0x040000de) && ((value & 0x00008000) >> 15))
    doDMA3();
}
