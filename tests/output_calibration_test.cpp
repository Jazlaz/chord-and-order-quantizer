#include "firmware_stubs/Arduino.h"
#include <cassert>
#include <cstdio>

uint32_t fakeTime = 0;
int fakePins[17] = {}, fakeADC[17] = {}, fakeModes[17] = {}, fakeDAC = -1;
void (*fakeInterrupt)() = nullptr;
void save(); void intDAC(int); void MCP(int); void PWM1(int); void PWM2(int);
void OLED_display();
#include "../firmware/HAGIWO_Dual_Quantizer/HAGIWO_Dual_Quantizer.ino"

int externalCode() {
  for (auto it = Wire.transmissions.rbegin(); it != Wire.transmissions.rend(); ++it) {
    if (it->address != 0x60) continue;
    assert(it->bytes.size() == 2 && it->bytes[0] <= 0x0F);
    return (int(it->bytes[0]) << 8) | it->bytes[1];
  }
  return -1;
}

int main() {
  // Independent example with nonuniform deviations at each octave.
  const uint16_t exampleMv[] = {995, 1990, 2980, 3980};
  const PitchOutput example = {1, exampleMv};
  assert(example.code(819) == 823 && example.code(1638) == 1646);
  assert(example.code(2457) == 2473 && example.code(3276) == 3292);
  const uint16_t highMv[] = {1010, 2010, 3010, 4010};
  const PitchOutput highOutput = {1, highMv};
  assert(highOutput.code(4095) == 4087 && highOutput.code(4100) == 4087);
  assert(example.code(4095) == 4095);
  const uint16_t invalid[] = {990, 1990, 1990, 3990};
  const PitchOutput invalidCurve = {4, invalid};
  const PitchOutput uncalibrated = {1, nullptr};
  int previous1 = -1, previous2 = -1;
  for (int step = -4; step <= 4096 * 4; ++step) {
    float pitch = step * 0.25f;
    int clipped = step < 0 ? 0 : (step > 4095 * 4 ? 4095 : step / 4);
    assert(invalidCurve.code(pitch) == clipped / 4);
    assert(uncalibrated.code(pitch) == clipped);
    int a = CV1_OUTPUT.code(pitch), b = CV2_OUTPUT.code(pitch);
    assert(a >= previous1 && a <= 1023 && b >= previous2 && b <= 4095);
    assert(a <= previous1 + 1 && b <= previous2 + 1);
    previous1 = a; previous2 = b;
  }
  assert(CV1_OUTPUT.code(0) == 0 && CV2_OUTPUT.code(0) == 0);
  assert(previous1 == CV1_OUTPUT.code(4095) && previous2 == CV2_OUTPUT.code(4095));

  // Drive the real sketch with a C-only scale and inspect both hardware writes.
  fakePins[10] = HIGH;
  Wire.record = true;
  setup();
  oldPosition = 0;
  assert(fakeDAC == 0 && externalCode() == 0);
  for (int octave = 0; octave <= 5; ++octave) {
    fakeADC[8] = fakeADC[9] = 728 * octave;
    fakeTime += 100000;
    loop();
    assert(CV_out1 == 819 * octave && CV_out2 == CV_out1);
    assert(fakeDAC == CV1_OUTPUT.code(CV_out1));
    assert(externalCode() == CV2_OUTPUT.code(CV_out2));
    std::printf("C%d: CV1 %d, CV2 %d\n", octave, fakeDAC, externalCode());
  }
  assert(EEPROM.commits == 0);
  std::puts("PASS: output calibration, fractional glides, bounds, fallback mapping and both DAC writes.");
}
