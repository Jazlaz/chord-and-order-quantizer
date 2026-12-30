#pragma once
#include <stdint.h>
#include <stddef.h>
#include <cmath>
typedef uint8_t byte;
static const int LOW = 0, HIGH = 1, INPUT = 0, OUTPUT = 1, INPUT_PULLUP = 2, CHANGE = 3, A0 = 0;
extern uint32_t fakeTime;
extern int fakePins[17], fakeADC[17], fakeModes[17], fakeDAC;
extern void (*fakeInterrupt)();
inline unsigned long micros() { return fakeTime; }
inline unsigned long millis() { return fakeTime / 1000; }
inline int digitalRead(int pin) { return fakePins[pin]; }
inline int analogRead(int pin) { return fakeADC[pin]; }
inline void analogWrite(int, int value) { fakeDAC = value; }
inline void analogWriteResolution(int) {}
inline void analogReadResolution(int) {}
inline void pinMode(int pin, int mode) { fakeModes[pin] = mode; }
inline void noInterrupts() {}
inline void interrupts() {}
inline int digitalPinToInterrupt(int pin) { return pin; }
inline void attachInterrupt(int, void (*callback)(), int) { fakeInterrupt = callback; }
struct FakePWMState {
  int duty = -1;
  int frequency = 0;
  unsigned calls = 0;
};
static FakePWMState fakePWM[17];
inline void pwm(int pin, int frequency, int duty) {
  fakePWM[pin].duty = duty;
  fakePWM[pin].frequency = frequency;
  ++fakePWM[pin].calls;
}
#define constrain(x, low, high) ((x) < (low) ? (low) : (x) > (high) ? (high) : (x))
#define bitRead(x, n) (((x) >> (n)) & 1U)
using std::abs;

