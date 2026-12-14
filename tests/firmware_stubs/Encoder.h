#pragma once
struct Encoder {
  long position = 0;
  Encoder(int, int) {}
  long read() { return position; }
};

