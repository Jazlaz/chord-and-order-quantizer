#include "firmware_stubs/Arduino.h"
#include <cassert>
#include <cstdio>
#include <fstream>
uint32_t fakeTime = 0;
int fakePins[17] = {}, fakeADC[17] = {}, fakeModes[17] = {}, fakeDAC = -1;
void (*fakeInterrupt)() = nullptr;
// Arduino's builder supplies these prototypes for .ino files.
void save(); void intDAC(int); void MCP(int); void PWM1(int); void PWM2(int);
void OLED_display();
#include "../firmware/HAGIWO_Dual_Quantizer/HAGIWO_Dual_Quantizer.ino"

void runAfter(uint32_t us) { fakeTime += us; loop(); }
void setPresetPin(bool high, uint32_t after) {
  fakeTime += after;
  fakePins[7] = high;
  fakeInterrupt();
}
void encoderPress(int menu, uint32_t holdMs) {
  i = menu; mode = 0;
  fakePins[10] = LOW;
  runAfter(1000);
  runAfter(21000);
  runAfter(holdMs * 1000);
  fakePins[10] = HIGH;
  runAfter(1000);
  runAfter(21000);
}
void render(const char *path) {
  OLED_display();
  assert(display.textFits);
  std::ofstream out(path);
  out << "P1\n128 64\n";
  for (int y = 0; y < 64; ++y) {
    for (int x = 0; x < 128; ++x)
      out << ((display.buffer[x + (y / 8) * 128] >> (y % 8)) & 1U) << ' ';
    out << '\n';
  }
}

int main() {
  fakePins[10] = HIGH;
  fakeADC[8] = fakeADC[9] = 700; // Fixed input: C1 with C-only scale.
  setup();
  oldPosition = 0;
  runAfter(100000);
  assert(fakeModes[7] == INPUT && fakeInterrupt != nullptr);
  assert(activePreset == 0 && presetBank.occupied == 1 && EEPROM.commits == 0);
  assert(CV_out1 == 819 && CV_out2 == 819);

  // Short STORE press is harmless; hold stores once and writes no global fields.
  encoderPress(36, 100);
  assert(EEPROM.commits == 0);
  encoderPress(30, 0); // Set channel 1 to +1 octave before storing slot 01.
  assert(oct1 == 3 && oct2 == 2 && CV_out1 == 1638 && CV_out2 == 819);
  encoderPress(36, 810);
  assert(EEPROM.commits == 1 && presetBankPersisted && !presetEdited());
  assert(presetBank.slots[0].octave1 == 3 && presetBank.slots[0].octave2 == 2);
  for (int address = 0; address < 32; ++address) assert(EEPROM.data[address] == 255);

  unpackScale(1U << 2, note1); // D-only channel 1.
  unpackScale(1U << 4, note2); // E-only channel 2.
  oct1 = 2; oct2 = 3; // The two slots have independent channel octave settings.
  rebuildScales();
  selectedPreset = 2;
  encoderPress(36, 810);
  assert(activePreset == 2 && presetBank.occupied == 5);
  assert(EEPROM.commits == 2 && CV_out1 == 955.5f && CV_out2 == 1911.0f);
  assert(presetBank.slots[2].octave1 == 2 && presetBank.slots[2].octave2 == 3);

  // An octave edit marks the preset dirty; explicit LOAD restores it at fixed CV.
  encoderPress(30, 0);
  assert(presetEdited() && CV_out1 == 1774.5f && CV_out2 == 1911.0f);
  encoderPress(35, 0);
  assert(!presetEdited() && oct1 == 2 && oct2 == 3 && CV_out1 == 955.5f);
  encoderPress(31, 0);
  assert(presetEdited() && CV_out2 == 2730.0f);
  encoderPress(35, 0);
  assert(!presetEdited() && oct2 == 3 && CV_out2 == 1911.0f);
  assert(EEPROM.commits == 2);

  // Same scales, only octaves differ: recall still recalculates both pitch outputs.
  presetBank.occupied |= 1U << 6;
  for (uint8_t octave1 = 0; octave1 <= 4; ++octave1) {
    for (uint8_t octave2 = 0; octave2 <= 4; ++octave2) {
      presetBank.slots[6] = {4, 16, octave1, octave2};
      loadPreset(6); loop();
      float expected1 = (14 + (int(octave1) - 2) * 12) * 68.25f;
      float expected2 = (16 + (int(octave2) - 2) * 12) * 68.25f;
      assert(CV_out1 == (expected1 < 0 ? 0 : expected1));
      assert(CV_out2 == (expected2 < 0 ? 0 : expected2));
    }
  }
  presetBank.occupied &= uint16_t(~(1U << 6));
  loadPreset(2); loop();
  assert(EEPROM.commits == 2);
  atk1 = 7; dcy1 = 13; atk2 = 9; dcy2 = 15;
  oct1 = 1; oct2 = 3; sens1 = 1; sens2 = 3;
  sync1 = sync2 = false;
  ad1 = ad2 = 399; ad_trg1 = ad_trg2 = false;

  // D7 alone advances; held HIGH, release bounce, and reads never write flash.
  setPresetPin(true, 100000);
  loop();
  assert(activePreset == 0 && note1[0] && note2[0]);
  assert(!ad_trg1 && !ad_trg2); // D7 no longer directly triggers envelopes.
  assert(atk1 == 7 && dcy1 == 13 && atk2 == 9 && dcy2 == 15);
  assert(oct1 == 3 && oct2 == 2 && sens1 == 1 && sens2 == 3);
  runAfter(500000);
  assert(activePreset == 0);
  setPresetPin(false, 1000); setPresetPin(true, 1000); loop();
  assert(activePreset == 0);
  setPresetPin(false, 1000); setPresetPin(true, 21000); loop();
  assert(activePreset == 2 && note1[2] && note2[4]);
  assert(oct1 == 2 && oct2 == 3);
  assert(EEPROM.commits == 2);

  // Capture edges while the main loop is busy, then consume each exactly once.
  for (int n = 0; n < 3; ++n) {
    setPresetPin(false, 1000); setPresetPin(true, 21000);
  }
  assert(pendingPresetAdvances == 3);
  loop(); assert(activePreset == 0);
  loop(); assert(activePreset == 2);
  loop(); assert(activePreset == 0 && pendingPresetAdvances == 0);
  assert(EEPROM.commits == 2);

  // An advance during a STORE hold cancels it rather than storing another slot.
  i = 36; mode = 0;
  fakePins[10] = LOW;
  runAfter(1000); runAfter(21000);
  assert(heldPresetAction == 36);
  setPresetPin(false, 1000); setPresetPin(true, 21000);
  runAfter(810000);
  assert(activePreset == 2 && heldPresetAction == -1 && EEPROM.commits == 2);
  fakePins[10] = HIGH;
  runAfter(1000); runAfter(21000);

  // Both scales and both octave settings survive a restart; envelopes are not stored.
  presetBank = {};
  presetBankPersisted = false;
  pendingPresetAdvances = 0;
  setup();
  assert(activePreset == 0 && presetBank.occupied == 5);
  assert(presetBank.slots[2].channel1 == 4 && presetBank.slots[2].channel2 == 16);
  assert(oct1 == 3 && oct2 == 2);
  assert(presetBank.slots[2].octave1 == 2 && presetBank.slots[2].octave2 == 3);
  assert(atk1 == 1 && dcy1 == 4 && atk2 == 2 && dcy2 == 6);
  assert(EEPROM.commits == 2);

  // Delete an occupied slot, skip it thereafter, and protect the final slot.
  selectedPreset = 2;
  encoderPress(37, 810);
  assert(presetBank.occupied == 1 && EEPROM.commits == 3);
  selectedPreset = 0;
  encoderPress(37, 810);
  assert(presetBank.occupied == 1 && EEPROM.commits == 3);

  // Simulate a retained version-1 bank plus valid old global octave settings.
  uint8_t legacyBank[PRESET_BANK_BYTES];
  encodePresetBank(presetBank, legacyBank);
  legacyBank[2] = 1;
  for (uint8_t slot = 0; slot < SCALE_PRESET_COUNT; ++slot) {
    legacyBank[5 + slot * 4 + 1] &= 0x0F;
    legacyBank[5 + slot * 4 + 3] &= 0x0F;
  }
  uint16_t crc = presetChecksum(legacyBank, PRESET_BANK_BYTES - 2);
  legacyBank[PRESET_BANK_BYTES - 2] = uint8_t(crc);
  legacyBank[PRESET_BANK_BYTES - 1] = uint8_t(crc >> 8);
  for (uint8_t n = 0; n < PRESET_BANK_BYTES; ++n)
    EEPROM.write(PRESET_EEPROM_BASE + n, legacyBank[n]);
  const uint8_t legacySettings[15] = {0, 1, 0, 1, 0, 1, 4, 2, 6, 1, 1, 1, 3, 2, 2};
  for (uint8_t n = 0; n < 15; ++n) EEPROM.write(n, legacySettings[n]);
  EEPROM.commit();
  presetBank = {}; presetBankPersisted = false;
  setup();
  assert(presetBankPersisted && activePreset == 0 && presetBank.occupied == 1);
  assert(oct1 == 1 && oct2 == 3 && note1[0] && note2[0]);
  assert(EEPROM.commits == 4); // Migration alone does not write flash.
  encoderPress(36, 810);
  assert(EEPROM.commits == 5 && EEPROM.read(PRESET_EEPROM_BASE + 2) == 2);
  for (uint8_t n = 0; n < 15; ++n) assert(EEPROM.read(n) == legacySettings[n]);
  presetBank = {}; presetBankPersisted = false;
  setup();
  assert(oct1 == 1 && oct2 == 3 && EEPROM.commits == 5);

  // Exercise text layout at the longest note/slot labels and menu messages.
  activePreset = 15;
  presetBank.occupied |= 0x8000;
  presetBank.slots[15] = {1, 1, 2, 2};
  unpackScale(2, note1); unpackScale(2, note2);
  CV_out1 = CV_out2 = 37 * 68.25f; // C#3.
  i = 1;
  render("tmp/quantizer-tests/preset-keyboard.pbm");
  i = 34; selectedPreset = 15; presetMessage = nullptr;
  render("tmp/quantizer-tests/preset-menu.pbm");
  for (int menu = 28; menu <= 37; ++menu) {
    i = menu; OLED_display(); assert(display.textFits);
  }
  std::puts("PASS: actual sketch under simulated GPIO/ADC/EEPROM: long-press store/clear, per-channel octave store/recall, all 25 octave pairs at fixed CV, octave dirty flags, unchanged envelope/sensitivity settings, D7-only advance, queued edges, zero flash writes during cycling, restart persistence, and OLED text layout.");
}
