#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace std;

void checkROM(ifstream &file) {
  if (!file) {
    cerr << "Error opening file!" << endl;
    exit(EXIT_FAILURE);
  }
  cout << "File found successfully!" << endl;
}
vector<unsigned char> getROMdata(ifstream &file, string &s) {
  uintmax_t fsize = filesystem::file_size(s);
  vector<unsigned char> buffer(fsize);
  if (fsize > 0) {
    file.read((char *)buffer.data(), fsize);
  }
  return buffer;
}

int main() {
  string s;
  cout << "Path to ROM File:" << endl;
  getline(cin, s);

  ifstream file(s, ios::binary);
  checkROM(file);

  vector<unsigned char> ROMdata = getROMdata(file, s);

  cout << ROMdata.size() << endl;
  for (int i = 0; i < 4; i++) {
    cout << hex << setw(2) << setfill('0') << +ROMdata[i] << " ";
  }

  return 0;
}
