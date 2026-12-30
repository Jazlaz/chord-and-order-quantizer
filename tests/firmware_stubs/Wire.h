#pragma once
#include "Arduino.h"
#include <vector>
struct FakeWire {
  struct Transmission { int address; std::vector<uint8_t> bytes; };
  bool record = false;
  int address = 0;
  std::vector<uint8_t> bytes;
  std::vector<Transmission> transmissions;
  void begin() {}
  void setClock(uint32_t) {}
  void beginTransmission(int target) {
    if (record) { address = target; bytes.clear(); }
  }
  void write(uint8_t value) { if (record) bytes.push_back(value); }
  void write(const uint8_t *data, size_t count) {
    if (record) bytes.insert(bytes.end(), data, data + count);
  }
  void endTransmission() {
    if (record) transmissions.push_back({address, bytes});
  }
};
static FakeWire Wire;

