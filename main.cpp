#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sys/types.h>
#include <vector>
using namespace std;

vector<unsigned char> ROMdata;
vector<uint8_t> EWRAM(256 * 1024, 0);
vector<uint8_t> IWRAM(32 * 1024, 0);
vector<uint32_t> registers(16, 0);
uint32_t CPSR = 0;

void checkROM(ifstream &file) {
  if (!file) {
    cerr << "Error opening file!" << endl;
    exit(EXIT_FAILURE);
  }
  cout << "File found successfully!" << endl;
}
void getROMdata(ifstream &file, string &s) {
  uintmax_t fsize = filesystem::file_size(s);
  vector<unsigned char> buffer(fsize);
  if (fsize > 0) {
    file.read((char *)buffer.data(), fsize);
  }
  ROMdata = buffer;
}

uint8_t readByte(uint32_t addr) {
  if (addr >= 0x08000000 && addr < 0x08000000 + ROMdata.size()) {
    // it means the adress is inside ROM...
    return ROMdata[addr - 0x08000000];
  } else if (addr >= 0x02000000 && addr < 0x02000000 + EWRAM.size()) {
    // it means addr is inside EWRAM
    return EWRAM[addr - 0x02000000];
  } else if (addr >= 0x03000000 && addr < 0x03000000 + IWRAM.size()) {
    // it means addr is inside IWRAM
    return IWRAM[addr - 0x03000000];
  } else {
    cerr << "error reading address!" << endl;
    return 0;
  }
}
void writeByte(uint32_t addr, uint8_t value) {
  if (addr >= 0x08000000 && addr < 0x08000000 + ROMdata.size()) {
    cerr << "cannot write ROM!" << endl;
  } else if (addr >= 0x02000000 && addr < 0x02000000 + EWRAM.size()) {
    EWRAM[addr - 0x02000000] = value; // EWRAM
  } else if (addr >= 0x03000000 && addr < 0x03000000 + IWRAM.size()) {
    IWRAM[addr - 0x03000000] = value; // IWRAM
  } else {
    cerr << "error writing address!" << endl;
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
}

bool cpuStep() {

  uint32_t instruction = readWord(registers[15]);
  cout << hex << setfill('0') << setw(8) << +registers[15] << "\n";
  cout << hex << setfill('0') << setw(8) << +instruction << "\n" << endl;

  if ((instruction & 0x0E000000) == 0x0A000000) {
    cout << "BRANCH FOUND!" << endl;
    // branch destination = registers[15] + 8 + byte distance
    uint32_t byteDistance =
        4 * (instruction & 0x00FFFFFF); // 4 * lowest 24 bits of instruction
    uint32_t destination = registers[15] + 8 + byteDistance;
    registers[15] = destination;
    cout << "executed!\n" << endl;
  } else if ((instruction & 0x0E000000) == 0x02000000 &&
             (instruction & 0x01E00000) == 0x01A00000) { // MOV
    uint32_t d = (instruction & 0x0000F000) >> 12;
    uint32_t r0 = (instruction & 0x000000F00) >> 8;
    uint32_t m = (instruction & 0x0000000FF);
    if (r0 == 0) {
      registers[d] = m;
      registers[15] = registers[15] + 4;
      cout << hex << setfill('0') << setw(8) << +registers[d] << "\n";
    } else {
      cerr << "not implemented yet!" << endl;
      return 0;
    }

  } else if ((instruction & 0x0FF00000) == 0x01200000 &&
             (instruction & 0x0000FFF0) == 0x0000F000) { // MSR
    uint32_t lm = (instruction & 0x000F0000) >> 16;
    uint32_t r0 = (instruction & 0x0000000F); // source register
    if (lm & 8)
      CPSR = (CPSR & ~0xFF000000) | (registers[r0] & 0xFF000000);
    if (lm & 4)
      CPSR = (CPSR & ~0x00FF0000) | (registers[r0] & 0x00FF0000);
    if (lm & 2)
      CPSR = (CPSR & ~0x0000FF00) | (registers[r0] & 0x0000FF00);
    if (lm & 1)
      CPSR = (CPSR & ~0x000000FF) | (registers[r0] & 0x000000FF);
    registers[15] += 4;
    cout << hex << setfill('0') << setw(8) << +CPSR << "\n" << endl;

  } else if ((instruction & 0x0FF00000) == 0x05900000) { // LDR
    uint32_t br = (instruction & 0x000F0000) >> 16;      // PC
    uint32_t dr = (instruction & 0x0000F000) >> 12;      // SR
    uint32_t offset = (instruction & 0x00000FFF);
    if (br == 15)
      offset += 8;
    uint32_t destination = registers[br] + offset;
    registers[dr] = readWord(destination);
    if (dr != 15)
      registers[15] += 4;
    cout << hex << setfill('0') << setw(8) << +registers[dr] << "\n" << endl;
  } else if ((instruction & 0x0E000000) == 0x02000000 &&
             (instruction & 0x01E00000) == 0x00800000) { // ADD
    uint32_t sr = (instruction & 0x000F0000) >> 16;
    uint32_t d = (instruction & 0x0000F000) >> 12;
    uint32_t r0 = (instruction & 0x00000F00) >> 8;
    uint32_t m = (instruction & 0x000000FF);
    uint32_t operand1 = registers[sr];
    if (sr == 15)
      operand1 += 8;
    uint32_t destination = operand1 + m;
    if (r0 == 0) {
      registers[d] = destination;
      if (d != 15)
        registers[15] += 4;
      cout << hex << setfill('0') << setw(8) << +registers[d] << "\n" << endl;
    } else {
      cerr << "not implemented yet!" << endl;
      return 0;
    }
  } else if ((instruction & 0x0FF00000) == 0x05800000) { // STR
    uint32_t br = (instruction & 0x000F0000) >> 16;
    uint32_t sr = (instruction & 0x00000F000) >> 12;
    uint32_t offset = (instruction & 0x00000FFF);
    if (br == 15)
      offset += 8;
    uint32_t destination = registers[br] + offset;
    writeWord(destination, registers[sr]);
    registers[15] += 4;
    cout << hex << setfill('0') << setw(8) << +readWord(destination) << "\n"
         << endl;

  } else {
    cerr << "Not implemented yet!" << endl;
    return 0;
  }
  return 1;
}

int main() {
  string s;
  cout << "Path to ROM File:" << endl;
  getline(cin, s);
  if (s.empty())
    s = "FR.gba";

  ifstream file(s, ios::binary);
  checkROM(file);
  getROMdata(file, s);

  registers[15] = 0x08000000; // registers[15] is the program counter(P.C.) ,
                              // registers[13] is Stack pointer(S.P)
  for (int i = 0; i < 20; i++)
    if (!cpuStep())
      break;

  return 0;
}
