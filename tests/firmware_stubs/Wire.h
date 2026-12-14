#pragma once
#include "Arduino.h"
struct FakeWire {
  void begin() {}
  void setClock(uint32_t) {}
  void beginTransmission(int) {}
  void write(uint8_t) {}
  void write(const uint8_t *, size_t) {}
  void endTransmission() {}
};
static FakeWire Wire;

