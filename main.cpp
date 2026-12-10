#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>
using namespace std;

vector<unsigned char> ROMdata;
vector<uint8_t> EWRAM(256 * 1024, 0);
vector<uint8_t> IWRAM(32 * 1024, 0);
vector<uint32_t> registers(16, 0);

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

int main() {
  string s;
  cout << "Path to ROM File:" << endl;
  getline(cin, s);

  ifstream file(s, ios::binary);
  checkROM(file);
  getROMdata(file, s);

  return 0;
}
