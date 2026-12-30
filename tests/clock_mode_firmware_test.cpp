#include "firmware_stubs/Arduino.h"
#include <cassert>
#include <cstdio>
#include <fstream>

uint32_t fakeTime = 0;
int fakePins[17] = {}, fakeADC[17] = {}, fakeModes[17] = {}, fakeDAC = -1;
void (*fakeInterrupt)() = nullptr;
void save(); void intDAC(int); void MCP(int); void PWM1(int); void PWM2(int);
void OLED_display();
#include "../firmware/HAGIWO_Dual_Quantizer/HAGIWO_Dual_Quantizer.ino"

void tick(uint32_t us) {
  fakeTime += us; loop();
  assert(CV_out1 >= 0 && CV_out1 <= 4095 && CV_out2 >= 0 && CV_out2 <= 4095);
}
void click(int selection) {
  i = selection; mode = 0;
  fakePins[10] = LOW; tick(1000); tick(21000);
  fakePins[10] = HIGH; tick(1000); tick(21000);
}
void pulse() {
  fakePins[7] = LOW; fakeInterrupt(); tick(21000);
  fakePins[7] = HIGH; fakeInterrupt(); tick(1);
}
void queuePulse() {
  fakePins[7] = LOW; fakeInterrupt(); fakeTime += 21000;
  fakePins[7] = HIGH; fakeInterrupt();
}
void render(const char *path) {
  i = CLOCK_MODE_MENU; OLED_display();
  assert(display.textFits && display.graphicsFit);
  std::ofstream out(path); out << "P1\n128 64\n";
  for (int y = 0; y < 64; ++y) {
    for (int x = 0; x < 128; ++x)
      out << ((display.buffer[x + (y / 8) * 128] >> (y % 8)) & 1U) << ' ';
    out << '\n';
  }
}

int main() {
  fakePins[10] = HIGH; fakeADC[8] = fakeADC[9] = 700;
  setup(); oldPosition = 0; tick(100000);
  assert(clockMode == CLOCK_PRESET && CV_out1 == 819 && CV_out2 == 819);
  presetBank.occupied = 3;
  presetBank.slots[0] = {0xFFF, 0xFFF, 2, 2};
  presetBank.slots[1] = {1, 4, 3, 2};
  loadPreset(0); tick(1); pulse();
  assert(activePreset == 1); // PRESET retains the existing advance behavior.
  loadPreset(0); tick(1); selectedPreset = 0; save();
  unsigned commits = EEPROM.commits;
  click(CLOCK_MODE_MENU);
  assert(clockMode == CLOCK_SAMPLE && presetEdited() && EEPROM.commits == commits);

  ad1 = ad2 = 399; ad_trg1 = ad_trg2 = false;
  fakeADC[8] = 1400; fakeADC[9] = 2100;
  tick(100000);
  assert(CV_out1 == 819 && CV_out2 == 819 && !ad_trg1 && !ad_trg2);
  pulse();
  assert(activePreset == 0 && CV_out1 == 1638 && CV_out2 == 35 * 68.25f);
  assert(ad_trg1 && ad_trg2);
  float held1 = CV_out1, held2 = CV_out2;
  fakeADC[8] = fakeADC[9] = 840;
  tick(100000); fakeInterrupt(); tick(100000);
  assert(CV_out1 == held1 && CV_out2 == held2); // Held HIGH never captures again.
  fakePins[7] = LOW; fakeInterrupt(); fakeTime += 1000;
  fakePins[7] = HIGH; fakeInterrupt(); tick(1);
  assert(CV_out1 == held1 && CV_out2 == held2); // Short release bounce rejected.
  pulse();
  assert(CV_out1 == 14 * 68.25f && CV_out2 == 14 * 68.25f && activePreset == 0);
  ad1 = ad2 = 399; ad_trg1 = ad_trg2 = false;
  pulse();
  assert(!ad_trg1 && !ad_trg2); // Same captured note does not retrigger ENV NOTE.

  // Edits and manual recall wait for the next clock in SAMPLE mode.
  held1 = CV_out1; click(30);
  assert(forceQuantize1 && CV_out1 == held1);
  pulse(); assert(CV_out1 == 26 * 68.25f && !forceQuantize1);
  held1 = CV_out1; held2 = CV_out2;
  selectedPreset = 1; click(PRESET_LOAD_MENU);
  assert(activePreset == 1 && clockMode == CLOCK_SAMPLE);
  assert(CV_out1 == held1 && CV_out2 == held2);
  pulse(); assert(activePreset == 1 && CV_out1 == 24 * 68.25f);

  // Slide timing follows continuously observed input; the ramp completes during hold.
  loadPreset(0); slide1 = 1; slide2 = 0;
  fakeADC[8] = fakeADC[9] = 700; pulse();
  assert(CV_out1 == 819);
  for (int step = 1; step <= 9; ++step) {
    fakeADC[8] = fakeADC[9] = 700 + step * 4; tick(2000);
    assert(CV_out1 == 819);
  }
  pulse();
  assert(slideQuantizer1.target == 13 * 68.25f && slideQuantizer1.ramp.duration > 0);
  assert(CV_out1 == 819 && CV_out2 == 13 * 68.25f);
  fakeADC[8] = fakeADC[9] = 3000;
  tick(slideQuantizer1.ramp.duration + 1);
  assert(CV_out1 == 13 * 68.25f && slideQuantizer1.target == 13 * 68.25f);
  assert(activePreset == 0 && EEPROM.commits == commits);

  // A mode change discards pending pulses, in both directions.
  queuePulse(); queuePulse(); assert(pendingClockPulses == 2);
  setClockMode(CLOCK_PRESET); assert(pendingClockPulses == 0);
  tick(1); assert(activePreset == 0);
  assert(CV_out1 != 13 * 68.25f); // PRESET also restores continuous quantization.
  queuePulse(); queuePulse(); assert(pendingClockPulses == 2);
  setClockMode(CLOCK_SAMPLE); assert(pendingClockPulses == 0);
  tick(1); assert(activePreset == 0);

  // Overdue SAMPLE pulses coalesce into one fresh capture, never replay stale CV.
  slide1 = slide2 = 0;
  queuePulse(); queuePulse(); queuePulse();
  fakeADC[8] = fakeADC[9] = 700; tick(1);
  assert(pendingClockPulses == 0 && CV_out1 == 819 && activePreset == 0);
  fakeADC[8] = fakeADC[9] = 1400; tick(100000);
  assert(CV_out1 == 819 && CV_out2 == 819);

  // STORE persists the global mode without changing the preset-bank format.
  selectedPreset = 0; save();
  assert(EEPROM.commits == commits + 1 && !presetEdited());
  assert(EEPROM.read(PRESET_EEPROM_BASE + 2) == 3);
  assert(EEPROM.read(CLOCK_MODE_EEPROM_BASE + 2) == CLOCK_SAMPLE);
  presetBank = {}; presetBankPersisted = false;
  setup(); tick(100000);
  assert(clockMode == CLOCK_SAMPLE && activePreset == 0 && CV_out1 == 0 && CV_out2 == 0);
  fakeInterrupt(); tick(100000); // HIGH at boot is not a new pulse.
  assert(CV_out1 == 0 && CV_out2 == 0);
  pulse(); assert(CV_out1 == 1638 && CV_out2 == 1638);
  assert(EEPROM.commits == commits + 1);
  EEPROM.data[CLOCK_MODE_EEPROM_BASE + 3] ^= 1;
  setup(); tick(100000);
  assert(clockMode == CLOCK_PRESET && CV_out1 == 1638); // Invalid mode tag falls back safely.

  for (int value = 0; value <= 1; ++value) {
    setClockMode(value);
    for (int selection = 0; selection <= LAST_MENU; ++selection) {
      i = selection; OLED_display(); assert(display.textFits && display.graphicsFit);
    }
    render(value == 0 ? "tmp/quantizer-tests/clock-mode-preset.pbm" :
                        "tmp/quantizer-tests/clock-mode-sample.pbm");
  }
  i = 0; mode = 0; oldPosition = 0; myEnc.position = 4; tick(1);
  assert(i == LAST_MENU);
  myEnc.position = 0; tick(1); assert(i == 0);
  std::puts("PASS: PRESET/SAMPLE menu, both-channel capture/hold, slide completion, note-only envelopes, edits/recall, pulse debounce/queue, mode persistence, startup, mode switching and OLED bounds.");
}
