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
  fakeTime += us;
  loop();
  assert(CV_out1 >= 0 && CV_out1 <= 4095 && CV_out2 >= 0 && CV_out2 <= 4095);
}
void press(int selection) {
  i = selection; mode = 0;
  fakePins[10] = LOW;
  tick(1000); tick(21000);
}
void release() {
  fakePins[10] = HIGH;
  tick(1000); tick(21000);
}
void hold(int selection) { press(selection); tick(810000); release(); }
unsigned pixel(int x, int y) {
  return (display.buffer[x + (y / 8) * 128] >> (y % 8)) & 1U;
}

int main() {
  fakePins[10] = HIGH;
  fakeADC[8] = fakeADC[9] = 700;
  setup(); oldPosition = 0; tick(100000);

  // Every note on both channels: short click, long click, repeat hold and off/on.
  for (int channel = 0; channel < 2; ++channel) {
    for (int note = 0; note < 12; ++note) {
      bool *notes = channel == 0 ? note1 : note2;
      uint16_t &slides = channel == 0 ? slide1 : slide2;
      uint16_t bit = 1U << note;
      unpackScale(bit, notes); slides = 0; rebuildScales();
      int selection = channel * 14 + note;
      press(selection);
      assert(notes[note] && slides == 0); // Never toggle the note on button-down.
      tick(790000);
      assert(notes[note] && slides == 0);
      tick(11000);
      assert(notes[note] && slides == bit);
      tick(2000000);
      assert(notes[note] && slides == bit); // Hold cannot repeat.
      release();
      assert(notes[note] && slides == bit);
      hold(selection);
      assert(notes[note] && slides == 0); // Second long press removes only slide.
      press(selection); tick(50000); release();
      assert(!notes[note] && slides == 0);
      hold(selection);
      assert(notes[note] && slides == bit); // Long press on an off note enables it.
      press(selection); release();
      assert(!notes[note] && slides == 0); // Disabling also clears its slide flag.
      press(selection); release();
      assert(notes[note] && slides == 0);
    }
  }
  assert(EEPROM.commits == 0);

  // Scrolling or a preset pulse cancels a held note edit.
  unpackScale(1, note1); unpackScale(1, note2); slide1 = slide2 = 0; rebuildScales();
  press(0); i = 1; tick(810000); release();
  assert(packScale(note1) == 1 && slide1 == 0);
  presetBank.occupied = 3;
  presetBank.slots[1] = {4, 16, 2, 2};
  press(0);
  fakeTime += 21000; fakePins[7] = HIGH; fakeInterrupt(); tick(1000);
  assert(activePreset == 1 && heldNoteAction == -1);
  tick(810000); release();
  assert(packScale(note1) == 4 && packScale(note2) == 16 && slide1 == 0 && slide2 == 0);
  fakePins[7] = LOW; fakeInterrupt();

  // Both independent slide masks are part of dirty status, recall and restart.
  unpackScale(0x015, note1); unpackScale(0x015, note2);
  slide1 = 1; slide2 = 4; oct1 = oct2 = 2;
  selectedPreset = 0; presetBank.occupied = 1;
  save();
  assert(EEPROM.commits == 1 && !presetEdited());
  slide1 = slide2 = 0;
  assert(presetEdited()); loadPreset(0);
  assert(slide1 == 1 && slide2 == 4 && !presetEdited());
  presetBank = {}; presetBankPersisted = false;
  setup();
  assert(slide1 == 1 && slide2 == 4 && EEPROM.commits == 1);

  // Equal input ramps: CH1 leaves marked C with a glide, unmarked CH2 snaps to D.
  slide1 = 1; slide2 = 0;
  atk1 = atk2 = 8; dcy1 = dcy2 = 8; sync1 = sync2 = true;
  sens1 = sens2 = oct1 = oct2 = 2;
  fakeADC[8] = fakeADC[9] = 700;
  rebuildScales(); tick(20000);
  assert(CV_out1 == 819 && CV_out2 == 819);
  ad1 = ad2 = 399; ad_trg1 = ad_trg2 = false;
  for (int step = 1; step <= 16; ++step) {
    fakeADC[8] = fakeADC[9] = 700 + step * 4;
    tick(2000);
  }
  assert(slideQuantizer1.target == 955.5f && slideQuantizer2.target == 955.5f);
  assert(CV_out1 == 819 && CV_out2 == 955.5f);
  assert(ad_trg1 && ad_trg2 && ad1 == ad2);
  float previous = CV_out1;
  for (int step = 0; step < 100; ++step) {
    tick(1000);
    assert(CV_out1 >= previous && CV_out1 <= 955.5f);
    assert(ad1 == ad2 && ad_trg1 == ad_trg2); // No per-DAC-step retriggering.
    previous = CV_out1;
  }
  assert(CV_out1 == 955.5f && ad1 >= 90 && EEPROM.commits == 1);

  // Inspectable OLED fixture: the wave is black inside each white enabled circle.
  unpackScale(0x091, note1); unpackScale(0x204, note2);
  slide1 = 1U << 4; slide2 = 1U << 9;
  i = 4; OLED_display();
  assert(display.textFits && display.graphicsFit);
  assert(pixel(25, 18) == 0 && pixel(25, 15) == 1 && pixel(25, 13) == 1);
  assert(pixel(55, 46) == 0 && pixel(55, 43) == 1);
  assert(pixel(5, 18) == 1); // Ordinary enabled C retains its solid centre.
  std::ofstream out("tmp/quantizer-tests/slide-display.pbm");
  out << "P1\n128 64\n";
  for (int y = 0; y < 64; ++y) {
    for (int x = 0; x < 128; ++x) out << pixel(x, y) << ' ';
    out << '\n';
  }
  std::puts("PASS: all 24 long/short note controls, held-edit cancellation, slide persistence/dirty flags, independent CV glide, one envelope per note and OLED wave markers.");
}
