#pragma once
#include "Arduino.h"
#include <cstring>
struct FakeEEPROM {
  uint8_t data[1024];
  bool valid = false, dirty = false;
  unsigned commits = 0;
  FakeEEPROM() { std::memset(data, 255, sizeof data); }
  bool isValid() { return valid; }
  uint8_t read(int n) { return data[n]; }
  void write(int n, uint8_t value) {
    if (data[n] != value) { dirty = true; data[n] = value; }
  }
  void commit() {
    if (dirty) { ++commits; valid = true; dirty = false; }
  }
};
static FakeEEPROM EEPROM;

