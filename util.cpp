#include "functions.h"
#include "memory.h"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/types.h>
#include <vector>

void checkROM(std::ifstream &file) {
  if (!file) {
    std::cerr << "Error opening file!" << std::endl;
    exit(EXIT_FAILURE);
  }
  std::cout << "File found successfully!" << std::endl;
}
void getROMdata(std::ifstream &file, std::string &s) {
  uintmax_t fsize = std::filesystem::file_size(s);
  std::vector<unsigned char> buffer(fsize);
  if (fsize > 0) {
    file.read((char *)buffer.data(), fsize);
  }
  ROMdata = buffer;
}

int countSetBits16(uint16_t n) {
  int count = 0;
  while (n > 0) {
    n &= (n - 1);
    count++;
  }
  return count;
}

bool ThumbConditionCheck(uint8_t condition) {
  bool N = CPSR & 0x80000000;
  bool Z = CPSR & 0x40000000;
  bool C = CPSR & 0x20000000;
  bool V = CPSR & 0x10000000;
  switch (condition) {
  case 0x0:
    return Z; // EQ
  case 0x1:
    return !Z; // NE
  case 0x2:
    return C; // CS
  case 0x3:
    return !C; // CC
  case 0x4:
    return N; // MI
  case 0x5:
    return !N; // PL
  case 0x6:
    return V; // VS
  case 0x7:
    return !V; // VC
  case 0x8:
    return C && !Z; // HI
  case 0x9:
    return !C || Z; // LS
  case 0xA:
    return N == V; // GE
  case 0xB:
    return N != V; // LT
  case 0xC:
    return !Z && (N == V); // GT
  case 0xD:
    return Z || (N != V); // LE
  case 0xE:
    return true; // AL
  default:
    return false;
  }
}
void CPSRrefreshNZ(uint32_t destination) {
  CPSR &= ~(0xC0000000);
  if (destination & 0x80000000)
    CPSR |= 0x80000000;
  if (destination == 0)
    CPSR |= 0x40000000;
}

void doDMA3() {
  uint32_t CNT = readWord(0x040000dc);
  uint16_t count = (CNT & 0xFFFF);
  uint32_t source = readWord(0x040000d4);
  uint32_t destination = readWord(0x040000d8);
  for (int i = 0; i < count; i++) {
    writeWord(destination, readWord(source));
    source += 4;
    destination += 4;
  }
  CNT &= ~0x80000000;
  writeWord(0x040000dc, CNT);
  std::cout << std::hex << std::setfill('0') << std::setw(8) << +source
            << std::endl;
  std::cout << std::hex << std::setfill('0') << std::setw(8) << +destination
            << "\n";
  std::cout << std::hex << std::setfill('0') << std::setw(4) << +count << "\n";
}
