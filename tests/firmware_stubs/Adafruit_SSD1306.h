#pragma once
#include "Wire.h"
#include <cstring>
#include <cstdio>
#include "glcdfont.c" // Installed Adafruit classic font, for layout checks.
#define WHITE 1
#define BLACK 0
#define SSD1306_COLUMNADDR 0x21
#define SSD1306_PAGEADDR 0x22
#define SSD1306_SWITCHCAPVCC 2
struct Adafruit_SSD1306 {
  uint8_t buffer[1024] = {};
  int cursorX = 0, cursorY = 0;
  bool textFits = true;
  Adafruit_SSD1306(int, int, FakeWire *, int) {}
  void begin(int, int) {}
  void clearDisplay() { std::memset(buffer, 0, sizeof buffer); textFits = true; }
  void display() {}
  uint8_t *getBuffer() { return buffer; }
  void setTextSize(int) {}
  void setTextColor(int) {}
  void setCursor(int x, int y) { cursorX = x; cursorY = y; }
  void drawPixel(int x, int y, int color) {
    if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
    uint8_t &pixel = buffer[x + (y / 8) * 128];
    if (color) pixel |= 1U << (y % 8);
    else pixel &= ~(1U << (y % 8));
  }
  void fillRect(int x, int y, int w, int h, int color) {
    for (int yy = y; yy < y + h; ++yy)
      for (int xx = x; xx < x + w; ++xx) drawPixel(xx, yy, color);
  }
  void drawRoundRect(int x, int y, int w, int h, int, int color) {
    for (int xx = x + 1; xx < x + w - 1; ++xx) {
      drawPixel(xx, y, color); drawPixel(xx, y + h - 1, color);
    }
    for (int yy = y + 1; yy < y + h - 1; ++yy) {
      drawPixel(x, yy, color); drawPixel(x + w - 1, yy, color);
    }
  }
  void fillRoundRect(int x, int y, int w, int h, int, int color) { fillRect(x, y, w, h, color); }
  void drawTriangle(int, int, int, int, int, int, int) {}
  void fillTriangle(int, int, int, int, int, int, int) {}
  void print(const char *text) {
    while (*text) {
      uint8_t character = uint8_t(*text++);
      if (cursorX + 5 > 128 || cursorY + 7 > 64) textFits = false;
      for (int x = 0; x < 5; ++x) {
        uint8_t column = font[character * 5 + x];
        for (int y = 0; y < 7; ++y)
          if (column & (1U << y)) drawPixel(cursorX + x, cursorY + y, WHITE);
      }
      cursorX += 6;
    }
  }
  void print(int n) { char text[16]; std::snprintf(text, sizeof text, "%d", n); print(text); }
};

