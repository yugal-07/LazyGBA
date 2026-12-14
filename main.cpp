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
vector<uint8_t> PaletteRAM(1024, 0);
vector<uint8_t> MMIO(1024, 0);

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
  } else if (addr >= 0x05000000 && addr < 0x05000000 + PaletteRAM.size()) {
    // addr is inside Palette RAM
    return PaletteRAM[addr - 0x05000000];
  } else if (addr >= 0x04000000 && addr < 0x04000000 + MMIO.size()) {
    // addr is inside Memory Map I/O
    return MMIO[addr - 0x04000000];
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
  } else if (addr >= 0x05000000 && addr < 0x05000000 + PaletteRAM.size()) {
    PaletteRAM[addr - 0x05000000] = value; // Palette RAM
  } else if (addr >= 0x04000000 && addr < 0x04000000 + MMIO.size()) {
    MMIO[addr - 0x04000000] = value; // MMIO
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

uint16_t readHalf(uint32_t addr) {
  uint8_t b1 = readByte(addr);
  uint8_t b2 = readByte(addr + 1);
  return (b1) | (b2) << (8);
}
void writeHalf(uint32_t addr, uint16_t value) {
  writeByte(addr, value & 0x00FF);
  writeByte(addr + 1, (value & 0xFF00) >> 8);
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

bool cpuStep() {

  if ((CPSR & 0x00000020) == 0x00000020) { // Thumb mode - 16 bit instructions
    uint16_t halfword = readHalf(registers[15]);
    cout << hex << setfill('0') << setw(8) << +registers[15] << "\n";
    cout << hex << setfill('0') << setw(4) << +halfword << "\n";

    if ((halfword & 0xFE00) == 0xB400) { // PUSH
      uint16_t rb = (halfword & 0x0100);
      uint16_t rl = (halfword & 0x00FF);
      int count = countSetBits16(rl);
      if (countSetBits16(rb))
        count++;
      registers[13] = registers[13] - (count * 4);
      uint32_t sp = registers[13];
      for (int i = 0; i < 8; i++) {
        if ((rl >> i) & 1) {
          writeWord(sp, registers[i]);
          sp += 4;
        }
      }
      if (rb != 0) {
        writeWord(sp, registers[14]);
        sp += 4;
      }
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[13] << "\n" << endl;
      return 1;
    } else if (((halfword & 0xFC00) == 0x4400) &&
               (halfword & 0x0300) == 0x0200) { // thumb MOV register
      uint16_t h1 = (halfword & 0x0080) >> 7;
      uint16_t h2 = (halfword & 0x0040) >> 6;
      uint16_t rm = (halfword & 0x0038) >> 3;
      uint16_t rd = (halfword & 0x0007);
      uint16_t destination = rd;
      if (h1)
        destination += 8;
      uint16_t sourceNO = rm;
      if (h2)
        sourceNO += 8;
      registers[destination] = registers[sourceNO];
      if (destination != 15)
        registers[15] += 2;
      else {
        if (registers[15] & 0x00000001) {
          CPSR |= 0x00000020;
          registers[15] &= ~0x00000001;
        } else {
          CPSR &= ~0x00000020;
          registers[15] &= ~0x00000001;
          registers[15] &= ~0x00000002;
        }
      }
      cout << hex << setfill('0') << setw(8) << +registers[destination] << "\n"
           << endl;
      return 1;
    } else if (((halfword & 0xFC00) == 0x4400) &&
               (halfword & 0x0300) == 0x0000) { // ADD high register
      uint16_t h1 = (halfword & 0x0080) >> 7;
      uint16_t h2 = (halfword & 0x0040) >> 6;
      uint16_t rm = (halfword & 0x0038) >> 3;
      uint16_t rd = (halfword & 0x0007);
      uint16_t destination = rd;
      if (h1)
        destination += 8;
      uint16_t sourceNO = rm;
      if (h2)
        sourceNO += 8;
      registers[destination] = registers[destination] + registers[sourceNO];
      if (destination != 15)
        registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[destination] << "\n"
           << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x2000) { // MOVS immediate
      uint16_t d = (halfword & 0x0700) >> 8;
      uint16_t m = (halfword & 0x00FF);
      registers[d] = m;
      CPSRrefreshNZ(registers[d]);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[d] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0xF000) { // thumb BL
      uint16_t halfword2 = readHalf(registers[15] + 2);
      if ((halfword2 & 0xD000) == 0xD000) {
        uint16_t s = (halfword & 0x0400) >> 10;
        uint16_t imm10 = (halfword & 0x03FF);
        uint16_t J1 = (halfword2 & 0x2000) >> 13;
        uint16_t J2 = (halfword2 & 0x0800) >> 11;
        uint16_t imm11 = (halfword2 & 0x07FF);
        uint16_t I1 = 0, I2 = 0;
        if (J1 == s)
          I1 = 1;
        if (J2 == s)
          I2 = 1;
        uint32_t offset = (s) << (24) | (I1) << (23) | (I2) << (22) |
                          (imm10 << 12) | (imm11 << 1);
        if (s)
          offset |= 0xFE000000;
        uint32_t returnaddr = registers[15] + 4;
        registers[14] = (returnaddr | 0x00000001);
        registers[15] = returnaddr + offset;

        cout << hex << setfill('0') << setw(8) << +registers[15] << "\n"
             << endl;
        return 1;
      } else {
        cerr << "not implemented yett!" << endl;
        return 0;
      }
    } else if ((halfword & 0xFF00) == 0xDF00) { // SVC
      uint16_t sn = (halfword & 0x00FF);
      cout << hex << setfill('0') << setw(4) << +sn << "\n" << endl;
      registers[15] += 2;
      return 1;
    } else if ((halfword & 0xFF80) == 0x4700) { // Thumb BX - switch to ARM
      uint16_t sr = (halfword & 0x0078) >> 3;
      uint32_t target_value = registers[sr];
      if (target_value & 0x00000001) {
        CPSR |= 0x00000020;
        registers[15] = (target_value & ~0x00000001);
      } else {
        CPSR &= ~0x00000020;
        registers[15] = (target_value & ~0x00000002);
      }
      cout << hex << setfill('0') << setw(8) << +registers[15] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x0000) { // LSLS immediate
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t sr = (halfword & 0x0038) >> 3;
      uint16_t dr = (halfword & 0x0007);
      registers[dr] = registers[sr] << imm5;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[dr] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x4800) { // Thumb LDR literal
      uint16_t rd = (halfword & 0x0700) >> 8;
      uint16_t imm8 = (halfword & 0x00FF);
      uint16_t offset = imm8 * 4;
      uint32_t addr = ((registers[15] + 4) & ~0x00000003) + offset;
      registers[rd] = readWord(addr);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFE00) == 0x1C00) { // ADDS immediate - 3 bit
      uint16_t imm3 = (halfword & 0x01C0) >> 6;
      uint16_t sr = (halfword & 0x0038) >> 3;
      uint16_t dr = (halfword & 0x0007);
      registers[dr] = registers[sr] + imm3;
      CPSRrefreshNZ(registers[dr]);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[dr] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x8000) { // STRH
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t br = (halfword & 0x0038) >> 3;
      uint16_t sr = (halfword & 0x0007);
      uint32_t addr = registers[br] + imm5 * 2;
      uint16_t value = registers[sr] & 0xFFFF;
      writeHalf(addr, value);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(4) << +readHalf(addr) << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFE00) == 0x1800) { // ADDS register
      uint16_t Rm = (halfword & 0x01C0) >> 6;
      uint16_t Rn = (halfword & 0x0038) >> 3;
      uint16_t dr = (halfword & 0x0007);
      registers[dr] = registers[Rm] + registers[Rn];
      CPSRrefreshNZ(registers[dr]);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[dr] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x7000) { // STRB immediate
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t br = (halfword & 0x0038) >> 3;
      uint16_t sr = (halfword & 0x0007);
      uint32_t addr = registers[br] + imm5;
      writeByte(addr, registers[sr] & 0xFFFF);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(2) << +readByte(addr) << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x7800) { // LDRB immediate
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t br = (halfword & 0x0038) >> 3;
      uint16_t dr = (halfword & 0x0007);
      uint32_t addr = registers[br] + imm5;
      registers[dr] = readByte(addr);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[dr] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFFC0) == 0x4300) { // ORRS register
      uint16_t Rm = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint16_t destination = registers[Rd] | registers[Rm];
      registers[Rd] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x3000) { // ADDS immediate - 8 bit
      uint16_t Rd8 = (halfword & 0x0700) >> 8;
      uint16_t imm8 = (halfword & 0x00FF);
      uint32_t destination = registers[Rd8] + imm8;
      registers[Rd8] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd8] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x2800) { // CMP immediate
      uint16_t Rn = (halfword & 0x0700) >> 8;
      uint16_t imm8 = (halfword & 0x00FF);
      uint32_t destination = registers[Rn] - imm8;
      CPSR &= ~(0xF0000000);
      if (destination & 0x80000000)
        CPSR |= 0x80000000;
      if (destination == 0)
        CPSR |= 0x40000000;
      if (registers[Rn] >= imm8)
        CPSR |= 0x20000000;
      if ((registers[Rn] ^ imm8) & (registers[Rn] ^ destination) & 0x80000000)
        CPSR |= 0x10000000;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +CPSR << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF000) == 0xD000) { // BLE
      uint8_t cond = (halfword & 0x0F00) >> 8;
      uint16_t imm8 = (halfword & 0x00FF);
      int32_t offset = (imm8 & 0xFF);
      if (offset >= 0x80)
        offset -= 256;
      offset *= 2;
      if (ThumbConditionCheck(cond))
        registers[15] = (registers[15] + 4) + offset;
      else
        registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[15] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFE00) == 0xBC00) { // POP
      bool rbit = (halfword & 0x0100) >> 8;
      uint16_t rl = (halfword & 0x00FF);
      if (rbit) {
        for (int i = 0; i <= 7; i++) {
          if ((rl >> i) & 1) {
            registers[i] = readWord(registers[13]);
            registers[13] += 4;
          }
        }
        uint32_t val = readWord(registers[13]);
        registers[13] += 4;
        if (val & 0x00000001) {
          CPSR |= 0x00000020;
          registers[15] = val;
          registers[15] &= ~0x00000001;
        } else {
          CPSR &= ~0x00000020;
          registers[15] = val;
          registers[15] &= ~0x00000001;
          registers[15] &= ~0x00000002;
        }
        return 1;
      } else {
        for (int i = 0; i <= 7; i++) {
          if ((rl >> i) & 1) {
            registers[i] = readWord(registers[13]);
            registers[13] += 4;
          }
        }
        registers[15] += 2;
        cout << hex << setfill('0') << setw(8) << +registers[13] << "\n"
             << endl;
        return 1;
      }
    } else if ((halfword & 0xF800) == 0xC800) { // LDM
      uint16_t rn = (halfword & 0x0700) >> 8;
      uint16_t rl = (halfword & 0x00FF);
      uint32_t addr = registers[rn];
      for (int i = 0; i <= 7; i++)
        if ((rl >> i) & 1) {
          registers[i] = readWord(addr);
          addr += 4;
        }
      registers[rn] = addr;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[0] << "\n" << endl;
      cout << hex << setfill('0') << setw(8) << +registers[rn] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0xC000) { // STM
      uint16_t rn = (halfword & 0x0700) >> 8;
      uint16_t rl = (halfword & 0x00FF);
      uint32_t addr = registers[rn];
      for (int i = 0; i <= 7; i++)
        if ((rl >> i) & 1) {
          writeWord(addr, registers[i]);
          addr += 4;
        }
      registers[rn] = addr;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[0] << "\n" << endl;
      cout << hex << setfill('0') << setw(8) << +registers[rn] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x3800) { // SUBS
      uint16_t Rd8 = (halfword & 0x0700) >> 8;
      uint16_t imm8 = (halfword & 0x00FF);
      uint32_t destination = registers[Rd8] - imm8;
      registers[Rd8] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd8] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x6000) { // Thumb STR immediate
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t br = (halfword & 0x0038) >> 3;
      uint16_t sr = (halfword & 0x0007);
      uint32_t addr = registers[br] + imm5 * 4;
      writeWord(addr, registers[sr]);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +readWord(addr) << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x6800) { // Thumb LDR immediate
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t br = (halfword & 0x0038) >> 3;
      uint16_t dr = (halfword & 0x0007);
      uint32_t addr = registers[br] + imm5 * 4;
      registers[dr] = readWord(addr);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[dr] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x0800) { // Thumb LSRS immediate
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t Rm = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint32_t val = registers[Rm];
      if (imm5 == 0)
        val = 0;
      else
        val = val >> imm5;
      registers[Rd] = val;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x8800) { // Thumb LDRH immediate
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t br = (halfword & 0x0038) >> 3;
      uint16_t dr = (halfword & 0x0007);
      uint32_t addr = registers[br] + imm5 * 2;
      registers[dr] = readHalf(addr);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[dr] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) ==
               0xE000) { // B - Thumb unconditional branch
      uint16_t imm11 = (halfword & 0x07FF);
      int16_t offset = imm11;
      if (imm11 & 0x0400)
        offset -= 2048;
      offset *= 2;
      registers[15] = registers[15] + 4 + offset;
      cout << hex << setfill('0') << setw(8) << +registers[15] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFFC0) == 0x4000) { // ANDS register
      uint16_t Rm = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint16_t destination = registers[Rm] & registers[Rd];
      registers[Rd] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFFC0) == 0x4240) { // RSBS register
      uint16_t Rm = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint32_t destination = 0 - registers[Rm];
      registers[Rd] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x1000) { // ASRS immediate
      uint16_t imm5 = (halfword & 0x07C0) >> 6;
      uint16_t Rm = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint32_t val = registers[Rm];
      if (imm5 == 0)
        if (registers[Rm] & 0x80000000)
          val |= 0xFFFFFFFF;
        else
          val &= ~0xFFFFFFFF;
      else if (imm5 > 0) {
        val = val >> imm5;
        if (registers[Rm] & 0x80000000)
          val |= 0xFFFFFFFFu << (32 - imm5);
      }
      registers[Rd] = val;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFFC0) == 0x4280) { // Thumb CMP register
      uint16_t Rm = (halfword & 0x0038) >> 3;
      uint16_t Rn = (halfword & 0x0007);
      uint32_t destination = registers[Rn] - registers[Rm];
      CPSR &= ~(0xF0000000);
      if (destination & 0x80000000)
        CPSR |= 0x80000000;
      if (destination == 0)
        CPSR |= 0x40000000;
      if (registers[Rn] >= registers[Rm])
        CPSR |= 0x20000000;
      if ((registers[Rn] ^ registers[Rm]) & (registers[Rn] ^ destination) &
          0x80000000)
        CPSR |= 0x10000000;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +CPSR << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFF00) ==
               0xB000) { // Thumb adjust SP (ADD/SUB immediate)
      bool sbit = (halfword & 0x0080) >> 7;
      uint16_t imm7 = (halfword & 0x007F);
      uint16_t offset = imm7 * 4;
      if (sbit)
        registers[13] -= offset;
      else
        registers[13] += offset;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[13] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0x9000) { // Thumb STR SP-relative
      uint16_t Rd = (halfword & 0x0700) >> 8;
      uint16_t imm8 = (halfword & 0x00FF);
      uint16_t offset = imm8 * 4;
      uint32_t addr = registers[13] + offset;
      writeWord(addr, registers[Rd]);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +readWord(addr) << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFE00) == 0x1E00) { // Thumb SUBS immediate
      uint16_t imm3 = (halfword & 0x01C0) >> 6;
      uint16_t Rn = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint32_t destination = registers[Rn] - imm3;
      registers[Rd] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFFC0) == 0x4040) { // EORS register
      uint16_t Rm = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint32_t destination = registers[Rd] ^ registers[Rm];
      registers[Rd] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFFC0) == 0x4340) { // MULS register
      uint16_t Rm = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint32_t destination = registers[Rd] * registers[Rm];
      registers[Rd] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xFE00) == 0x1A00) { // SUBS register
      uint16_t Rm = (halfword & 0x01C0) >> 6;
      uint16_t Rn = (halfword & 0x0038) >> 3;
      uint16_t Rd = (halfword & 0x0007);
      uint32_t destination = registers[Rn] - registers[Rm];
      registers[Rd] = destination;
      CPSRrefreshNZ(destination);
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    } else if ((halfword & 0xF800) == 0xA800) {
      uint16_t Rd = (halfword & 0x0700) >> 8;
      uint16_t imm8 = (halfword & 0x00FF);
      uint16_t offset = imm8 * 4;
      registers[Rd] = registers[13] + offset;
      registers[15] += 2;
      cout << hex << setfill('0') << setw(8) << +registers[Rd] << "\n" << endl;
      return 1;
    }

    cerr << "Thumb not implemented yet!" << endl;
    return 0;
  }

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
             (instruction & 0x01E00000) == 0x01A00000) { // MOV immediate
    uint32_t d = (instruction & 0x0000F000) >> 12;
    uint32_t r0 = (instruction & 0x000000F00) >> 8;
    uint32_t m = (instruction & 0x0000000FF);
    if (r0 == 0) {
      registers[d] = m;
      if (d != 15)
        registers[15] += 4;
      cout << hex << setfill('0') << setw(8) << +registers[d] << "\n";
    } else {
      cerr << "not implemented yet!" << endl;
      return 0;
    }
  } else if ((instruction & 0x0E000000) == 0x00000000 &&
             (instruction & 0x01E00000) == 0x01A00000) { // MOV register
    uint32_t d = (instruction & 0x0000F000) >> 12;
    uint32_t sr = (instruction & 0x0000000F);
    uint32_t cf = (instruction & 0x00000FF0) >> 4;
    if (cf == 0) {
      uint32_t operand = registers[sr];
      if (sr == 15)
        operand += 8;
      registers[d] = operand;
      if (d != 15)
        registers[15] += 4;
      cout << hex << setfill('0') << setw(8) << +registers[d] << "\n";
    } else {
      cerr << "not implemented yet!";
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
    uint32_t br = (instruction & 0x000F0000) >> 16;
    uint32_t dr = (instruction & 0x0000F000) >> 12;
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
  } else if ((instruction & 0x0FFFFFF0) ==
             0x012FFF10) { // BX - switch to thumb mode...
    uint32_t sr = (instruction & 0x0000000F);
    uint32_t target_value = registers[sr];
    if ((target_value & 0x00000001) == 0x00000001) {
      CPSR |= 0x00000020;
      registers[15] = (target_value & 0xFFFFFFFE);
    } else {
      CPSR &= 0xFFFFFFDF;
      registers[15] = (target_value & 0xFFFFFFFC);
    }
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

  registers[15] = 0x08000000; // registers[15] is the program counter(P.C.)
                              // registers[13] is Stack pointer(S.P)
                              // registers[14] is link register(L.R.)

  for (int i = 0; i < 50000; i++) {
    if (i != 0 && i % 10 == 0) {
      uint8_t v = readWord(0x04000006); // current VCOUNT byte
      writeWord(0x04000006, (v + 1) % 228);
    }
    if (!cpuStep())
      break;
  }
  return 0;
}
