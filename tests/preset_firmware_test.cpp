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
  encoderPress(PRESET_STORE_MENU, 100);
  assert(EEPROM.commits == 0);
  encoderPress(30, 0); // Set channel 1 to +1 octave before storing slot 01.
  assert(oct1 == 3 && oct2 == 2 && CV_out1 == 1638 && CV_out2 == 819);
  encoderPress(PRESET_STORE_MENU, 810);
  assert(EEPROM.commits == 1 && presetBankPersisted && !presetEdited());
  assert(presetBank.slots[0].octave1 == 3 && presetBank.slots[0].octave2 == 2);
  for (int address = 0; address < 32; ++address) assert(EEPROM.data[address] == 255);

  unpackScale(1U << 2, note1); // D-only channel 1.
  unpackScale(1U << 4, note2); // E-only channel 2.
  oct1 = 2; oct2 = 3; // The two slots have independent channel octave settings.
  rebuildScales();
  selectedPreset = 2;
  encoderPress(PRESET_STORE_MENU, 810);
  assert(activePreset == 2 && presetBank.occupied == 5);
  assert(EEPROM.commits == 2 && CV_out1 == 955.5f && CV_out2 == 1911.0f);
  assert(presetBank.slots[2].octave1 == 2 && presetBank.slots[2].octave2 == 3);

  // An octave edit marks the preset dirty; explicit LOAD restores it at fixed CV.
  encoderPress(30, 0);
  assert(presetEdited() && CV_out1 == 1774.5f && CV_out2 == 1911.0f);
  encoderPress(PRESET_LOAD_MENU, 0);
  assert(!presetEdited() && oct1 == 2 && oct2 == 3 && CV_out1 == 955.5f);
  encoderPress(31, 0);
  assert(presetEdited() && CV_out2 == 2730.0f);
  encoderPress(PRESET_LOAD_MENU, 0);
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
  assert(pendingClockPulses == 3);
  loop(); assert(activePreset == 0);
  loop(); assert(activePreset == 2);
  loop(); assert(activePreset == 0 && pendingClockPulses == 0);
  assert(EEPROM.commits == 2);

  // An advance during a STORE hold cancels it rather than storing another slot.
  i = PRESET_STORE_MENU; mode = 0;
  fakePins[10] = LOW;
  runAfter(1000); runAfter(21000);
  assert(heldPresetAction == PRESET_STORE_MENU);
  setPresetPin(false, 1000); setPresetPin(true, 21000);
  runAfter(810000);
  assert(activePreset == 2 && heldPresetAction == -1 && EEPROM.commits == 2);
  fakePins[10] = HIGH;
  runAfter(1000); runAfter(21000);

  // Both scales and both octave settings survive a restart; envelopes are not stored.
  presetBank = {};
  presetBankPersisted = false;
  pendingClockPulses = 0;
  setup();
  assert(activePreset == 0 && presetBank.occupied == 5);
  assert(presetBank.slots[2].channel1 == 4 && presetBank.slots[2].channel2 == 16);
  assert(oct1 == 3 && oct2 == 2);
  assert(presetBank.slots[2].octave1 == 2 && presetBank.slots[2].octave2 == 3);
  assert(atk1 == 1 && dcy1 == 4 && atk2 == 2 && dcy2 == 6);
  assert(EEPROM.commits == 2);

  // Delete an occupied slot, skip it thereafter, and protect the final slot.
  selectedPreset = 2;
  encoderPress(PRESET_CLEAR_MENU, 810);
  assert(presetBank.occupied == 1 && EEPROM.commits == 3);
  selectedPreset = 0;
  encoderPress(PRESET_CLEAR_MENU, 810);
  assert(presetBank.occupied == 1 && EEPROM.commits == 3);

  // Simulate a retained version-1 bank plus valid old global octave settings.
  uint8_t legacyBank[LEGACY_PRESET_BANK_BYTES] = {'S', 'P', 1};
  legacyBank[3] = uint8_t(presetBank.occupied);
  legacyBank[4] = uint8_t(presetBank.occupied >> 8);
  for (uint8_t slot = 0; slot < SCALE_PRESET_COUNT; ++slot) {
    legacyBank[5 + slot * 4] = uint8_t(presetBank.slots[slot].channel1);
    legacyBank[5 + slot * 4 + 1] = uint8_t(presetBank.slots[slot].channel1 >> 8);
    legacyBank[5 + slot * 4 + 2] = uint8_t(presetBank.slots[slot].channel2);
    legacyBank[5 + slot * 4 + 3] = uint8_t(presetBank.slots[slot].channel2 >> 8);
  }
  uint16_t crc = presetChecksum(legacyBank, LEGACY_PRESET_BANK_BYTES - 2);
  legacyBank[LEGACY_PRESET_BANK_BYTES - 2] = uint8_t(crc);
  legacyBank[LEGACY_PRESET_BANK_BYTES - 1] = uint8_t(crc >> 8);
  for (uint8_t n = 0; n < LEGACY_PRESET_BANK_BYTES; ++n)
    EEPROM.write(PRESET_EEPROM_BASE + n, legacyBank[n]);
  const uint8_t legacySettings[15] = {0, 1, 0, 1, 0, 1, 4, 2, 6, 1, 1, 1, 3, 2, 2};
  for (uint8_t n = 0; n < 15; ++n) EEPROM.write(n, legacySettings[n]);
  EEPROM.commit();
  presetBank = {}; presetBankPersisted = false;
  setup();
  assert(presetBankPersisted && activePreset == 0 && presetBank.occupied == 1);
  assert(oct1 == 1 && oct2 == 3 && note1[0] && note2[0]);
  assert(EEPROM.commits == 4); // Migration alone does not write flash.
  encoderPress(PRESET_STORE_MENU, 810);
  assert(EEPROM.commits == 5 && EEPROM.read(PRESET_EEPROM_BASE + 2) == 3);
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
  i = PRESET_SLOT_MENU; selectedPreset = 15; presetMessage = nullptr;
  render("tmp/quantizer-tests/preset-menu.pbm");
  for (int menu = 28; menu <= LAST_MENU; ++menu) {
    i = menu; OLED_display(); assert(display.textFits);
  }
  // Each chromatic menu item must highlight its own circle in either channel.
  const int circleX[12] = {5, 10, 15, 20, 25, 35, 40, 45, 50, 55, 60, 65};
  const int circleY[12] = {18, 6, 18, 6, 18, 18, 6, 18, 6, 18, 6, 18};
  auto pixel = [](int x, int y) {
    return (display.buffer[x + (y / 8) * 128] >> (y % 8)) & 1U;
  };
  for (int channel = 0; channel < 2; ++channel) {
    for (int note = 0; note < 12; ++note) {
      for (int enabled = 0; enabled <= 1; ++enabled) {
        unpackScale(enabled ? (1U << note) : 0, note1);
        unpackScale(enabled ? (1U << note) : 0, note2);
        i = channel * 14 + note;
        OLED_display();
        assert(display.textFits && display.graphicsFit);
        int x = circleX[note], y = channel * SECOND_CHANNEL_Y + circleY[note];
        assert(pixel(x, y) == unsigned(enabled)); // Filled / empty centre.
        assert(pixel(x, y - 3));                 // Note's outline.
        assert(pixel(x, y - 5));                 // Selection ring.
        assert(!pixel(x, y - 4));                // Gap between note and ring.
      }
    }
  }
  // Pitch refresh preserves the circles, chord labels and combined-scale footer.
  unpackScale(0xAB5, note1); // C major.
  unpackScale(0x5AD, note2); // C natural minor.
  i = 7;
  CV_out1 = 36 * 68.25f;
  CV_out2 = 43 * 68.25f;
  OLED_display();
  uint8_t beforeRefresh[sizeof display.buffer];
  std::memcpy(beforeRefresh, display.buffer, sizeof beforeRefresh);
  Wire.record = true;
  Wire.transmissions.clear();
  CV_out1 = 37 * 68.25f;
  CV_out2 = 44 * 68.25f;
  fakeTime += NOTE_DISPLAY_INTERVAL_MS * 1000;
  updateOutputNotes();
  assert(display.textFits && display.graphicsFit);
  assert(displayedNote1 == 37 && displayedNote2 == 44);
  assert(Wire.transmissions.size() == 5);
  const auto &topCommand = Wire.transmissions[0].bytes;
  const auto &bottomCommand = Wire.transmissions[2].bytes;
  assert(topCommand.size() == 7 && bottomCommand.size() == 7);
  assert(topCommand[2] == NOTE_STATUS_X && topCommand[3] == NOTE_STATUS_X + NOTE_STATUS_WIDTH - 1);
  assert(topCommand[5] == 0 && topCommand[6] == 0);
  assert(bottomCommand[5] == 3 && bottomCommand[6] == 4);
  for (int x = 0; x < 128; ++x) {
    if (x >= NOTE_STATUS_X && x < NOTE_STATUS_X + NOTE_STATUS_WIDTH) continue;
    for (int page = 0; page < 8; ++page)
      assert(display.buffer[page * 128 + x] == beforeRefresh[page * 128 + x]);
  }
  // A dirty-badge update sends only the bottom-left footer window.
  presetBank.slots[activePreset] = {packScale(note1), packScale(note2), uint8_t(oct1), uint8_t(oct2)};
  presetBankPersisted = true;
  Wire.transmissions.clear();
  fakeTime += NOTE_DISPLAY_INTERVAL_MS * 1000;
  updateOutputNotes();
  assert(Wire.transmissions.size() == 2);
  const auto &footerCommand = Wire.transmissions[0].bytes;
  assert(footerCommand[2] == PRESET_BADGE_X && footerCommand[3] == PRESET_BADGE_X + 17);
  assert(footerCommand[5] == 7 && footerCommand[6] == 7);
  Wire.record = false;
  for (int menu = 0; menu <= LAST_MENU; ++menu) {
    i = menu; OLED_display();
    assert(display.textFits && display.graphicsFit);
  }
  i = 7;
  render("tmp/quantizer-tests/note-circles.pbm");
  // Exercise the longest chord labels and scale footers at maximum bar widths.
  atk1 = atk2 = dcy1 = dcy2 = 26;
  for (uint16_t mask = 0; mask < 4096; ++mask) {
    unpackScale(mask, note1);
    unpackScale(mask, note2);
    OLED_display();
    assert(display.textFits && display.graphicsFit);
  }
  unpackScale((1<<0)|(1<<4)|(1<<7)|(1<<11), note1); // C major seventh.
  unpackScale((1<<2)|(1<<5)|(1<<9), note2);         // D minor.
  CV_out1 = 36 * 68.25f;
  CV_out2 = 38 * 68.25f;
  atk1 = 4; dcy1 = 10; atk2 = 6; dcy2 = 12;
  render("tmp/quantizer-tests/harmony-display.pbm");
  // The user's example: C major on CH1 plus D and B on CH2.
  unpackScale((1<<0)|(1<<4)|(1<<7), note1);
  unpackScale((1<<2)|(1<<11), note2);
  render("tmp/quantizer-tests/smart-scale-display.pbm");
  std::puts("PASS: actual sketch under simulated GPIO/ADC/EEPROM: long-press store/clear, per-channel octave store/recall, all 25 octave pairs at fixed CV, octave dirty flags, unchanged envelope/sensitivity settings, D7-only advance, queued edges, zero flash writes during cycling, restart persistence, and OLED text layout.");
}
