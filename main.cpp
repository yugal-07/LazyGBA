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
using namespace std;

vector<unsigned char> ROMdata;
vector<uint8_t> EWRAM(256 * 1024, 0);
vector<uint8_t> IWRAM(32 * 1024, 0);
vector<uint32_t> registers(16, 0);
uint32_t CPSR = 0;
vector<uint8_t> PaletteRAM(1024, 0);
vector<uint8_t> MMIO(1024, 0);
vector<uint8_t> VRAM(1024 * 96, 0);
vector<uint8_t> OAM(1024, 0);
vector<uint8_t> BIOS(1024 * 16, 0);
vector<uint8_t> SRAM(1024 * 32, 0);

struct nullbuf : streambuf {
  int overflow(int c) override { return c; }
};
nullbuf buffer;

int main(int argc, char *argv[]) {
  string s;
  cout << "Path to ROM File:" << endl;
  getline(cin, s);
  if (s.empty())
    s = "FR.gba";

  ifstream file(s, ios::binary);
  checkROM(file);
  getROMdata(file, s);

  registers[15] = 0x08000000; // registers[15] is the program counter(P.C.)
                              // registers[13] is Stack pointer(S.P)
                              // registers[14] is link register(L.R.)
  bool stopped = false;
  int limit = 1000000;
  if (argc > 1)
    limit = stoi(argv[1]);
  if (argc > 2 && string(argv[2]) == "q") {
    cout.rdbuf(&buffer);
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
  }
  if (!stopped)
    cerr << "step limit reached!" << endl;
  cerr << hex << setfill('0') << setw(8) << +registers[15] << "\n";
  return 0;
}
