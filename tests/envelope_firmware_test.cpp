#include "firmware_stubs/Arduino.h"
#include <cassert>
#include <cstdio>

uint32_t fakeTime = 0;
int fakePins[17] = {}, fakeADC[17] = {}, fakeModes[17] = {}, fakeDAC = -1;
void (*fakeInterrupt)() = nullptr;
void save(); void intDAC(int); void MCP(int); void PWM1(int); void PWM2(int);
void OLED_display();
#include "../firmware/HAGIWO_Dual_Quantizer/HAGIWO_Dual_Quantizer.ino"

void tick(uint32_t microseconds) {
  fakeTime += microseconds;
  loop();
  assert(fakePWM[1].frequency == 46000);
  assert(fakePWM[2].frequency == 46000);
  assert(fakePWM[1].duty >= 0 && fakePWM[1].duty <= 1023);
  assert(fakePWM[2].duty >= 0 && fakePWM[2].duty <= 1023);
}

void finishEnvelopes() {
  for (int step = 0; step < 405 && (ad_trg1 || ad_trg2); ++step) {
    tick(20000);
  }
  assert(!ad_trg1 && !ad_trg2);
  assert(fakePWM[1].duty == 1023 && fakePWM[2].duty == 1023);
}

int main() {
  fakePins[10] = HIGH;
  fakeADC[8] = fakeADC[9] = 700;
  setup();
  oldPosition = 0;
  tick(100000);
  assert(fakeModes[1] == OUTPUT && fakeModes[2] == OUTPUT);
  finishEnvelopes();

  // With the same settings, the two real-sketch envelopes must track exactly.
  for (int attack = 1; attack <= 26; ++attack) {
    for (int decay = 1; decay <= 26; ++decay) {
      atk1 = atk2 = attack;
      dcy1 = dcy2 = decay;
      sync1 = sync2 = true;
      oct1 = oct2 = (oct1 == 2 ? 3 : 2);
      forceQuantize1 = forceQuantize2 = true;
      tick(1);
      assert(ad_trg1 && ad_trg2);
      assert(ad1 == ad2);

      int minimumDuty = fakePWM[1].duty;
      int previousDuty = fakePWM[1].duty;
      for (int step = 0; step < 405 && ad_trg1; ++step) {
        int previousPhase = ad1;
        uint32_t interval = previousPhase < 200
            ? uint32_t(attack - 1) * uint32_t(attack - 1) * 8
            : uint32_t(decay - 1) * 600;
        tick(interval + 1);
        assert(ad1 == ad2 && ad_trg1 == ad_trg2);
        assert(fakePWM[1].duty == fakePWM[2].duty);
        if (ad1 < 200) assert(fakePWM[1].duty <= previousDuty);
        if (previousPhase >= 200) assert(fakePWM[1].duty >= previousDuty);
        if (fakePWM[1].duty < minimumDuty) minimumDuty = fakePWM[1].duty;
        previousDuty = fakePWM[1].duty;
      }
      assert(minimumDuty <= 32);
      assert(!ad_trg1 && !ad_trg2);
      assert(fakePWM[1].duty == 1023 && fakePWM[2].duty == 1023);
      tick(100000);
      assert(!ad_trg1 && !ad_trg2);
    }
  }

  // Changing only one pitch triggers only that channel's envelope.
  atk1 = atk2 = 4;
  dcy1 = dcy2 = 8;
  oct1 = (oct1 == 2 ? 3 : 2);
  forceQuantize1 = true;
  tick(1);
  assert(ad_trg1 && !ad_trg2);
  finishEnvelopes();
  oct2 = (oct2 == 2 ? 3 : 2);
  forceQuantize2 = true;
  tick(1);
  assert(!ad_trg1 && ad_trg2);
  finishEnvelopes();

  // ENV OFF suppresses new envelopes independently for each channel.
  sync1 = false;
  oct1 = (oct1 == 2 ? 3 : 2);
  forceQuantize1 = true;
  tick(1);
  assert(!ad_trg1);
  sync1 = true;
  sync2 = false;
  oct2 = (oct2 == 2 ? 3 : 2);
  forceQuantize2 = true;
  tick(1);
  assert(!ad_trg2);

  // Selecting a pitch-identical preset does not create a note-change envelope.
  sync1 = sync2 = true;
  presetBank.occupied = 3;
  presetBank.slots[0] = {packScale(note1), packScale(note2), uint8_t(oct1), uint8_t(oct2)};
  presetBank.slots[1] = presetBank.slots[0];
  loadPreset(0);
  tick(1);
  assert(!ad_trg1 && !ad_trg2);
  loadPreset(1);
  tick(1);
  assert(!ad_trg1 && !ad_trg2);

  assert(EEPROM.commits == 0);
  std::puts("PASS: ENV1/ENV2 PWM pin routing, all 676 attack/decay pairs, matched duty trajectories, independent note triggers, ENV OFF, pitch-identical presets, idle duty and zero flash writes.");
}
