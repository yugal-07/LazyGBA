#pragma once
#include <cstdint>
#include <fstream>
using namespace std;

bool cpuStep();

void checkROM(ifstream &file);
void getROMdata(ifstream &file, string &s);

uint8_t readByte(uint32_t addr);
void writeByte(uint32_t addr, uint8_t value);
uint32_t readWord(uint32_t addr);
void writeWord(uint32_t addr, uint32_t value);
uint16_t readHalf(uint32_t addr);
void writeHalf(uint32_t addr, uint16_t value);

int countSetBits16(uint16_t n);
bool ThumbConditionCheck(uint8_t condition);
void CPSRrefreshNZ(uint32_t destination);

void doDMA3();
