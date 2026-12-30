#include "../firmware/HAGIWO_Dual_Quantizer/scale_presets.h"
#include "../firmware/HAGIWO_Dual_Quantizer/quantizer_logic.h"
#include <cassert>
#include <cstdio>
#include <cstring>

void updateChecksum(uint8_t *bytes, uint8_t length = PRESET_BANK_BYTES) {
  uint16_t crc = presetChecksum(bytes, length - 2);
  bytes[length - 2] = uint8_t(crc);
  bytes[length - 1] = uint8_t(crc >> 8);
}

// Independent fixture for the previous scale-only format (no octave fields).
void encodeLegacyBank(const ScalePresetBank &bank, uint8_t *bytes, uint8_t version = 1) {
  bytes[0] = 'S'; bytes[1] = 'P'; bytes[2] = version;
  bytes[3] = uint8_t(bank.occupied); bytes[4] = uint8_t(bank.occupied >> 8);
  for (uint8_t slot = 0; slot < SCALE_PRESET_COUNT; ++slot) {
    uint8_t offset = 5 + slot * 4;
    uint16_t ch1 = bank.slots[slot].channel1;
    uint16_t ch2 = bank.slots[slot].channel2;
    if (version == 2) {
      ch1 |= uint16_t(bank.slots[slot].octave1) << 12;
      ch2 |= uint16_t(bank.slots[slot].octave2) << 12;
    }
    bytes[offset] = uint8_t(ch1);
    bytes[offset + 1] = uint8_t(ch1 >> 8);
    bytes[offset + 2] = uint8_t(ch2);
    bytes[offset + 3] = uint8_t(ch2 >> 8);
  }
  updateChecksum(bytes, LEGACY_PRESET_BANK_BYTES);
}

int main() {
  bool notes[12];
  ScalePresetBank bank = {};
  bank.occupied = 0xFFFF;
  uint8_t bytes[PRESET_BANK_BYTES];
  // All possible scales and all 25 octave pairs, across all 16 storage slots.
  for (int mask = 0; mask < 4096; ++mask) {
    unpackScale(mask, notes);
    assert(packScale(notes) == mask);
    for (uint8_t octave1 = 0; octave1 <= 4; ++octave1) {
      for (uint8_t octave2 = 0; octave2 <= 4; ++octave2) {
        for (int slot = 0; slot < 16; ++slot) {
          bank.slots[slot] = {uint16_t((mask + slot) & 4095),
                              uint16_t((4095 - mask + slot) & 4095), octave1, octave2};
          bank.slots[slot].slide1 = bank.slots[slot].channel1 & uint16_t(mask ^ 0x555);
          bank.slots[slot].slide2 = bank.slots[slot].channel2 & uint16_t(mask ^ 0xAAA);
        }
        encodePresetBank(bank, bytes);
        ScalePresetBank decoded = {};
        assert(decodePresetBank(bytes, decoded));
        assert(decoded.occupied == bank.occupied);
        for (int slot = 0; slot < 16; ++slot) {
          assert(decoded.slots[slot].channel1 == bank.slots[slot].channel1);
          assert(decoded.slots[slot].channel2 == bank.slots[slot].channel2);
          assert(decoded.slots[slot].octave1 == octave1 && decoded.slots[slot].octave2 == octave2);
          assert(decoded.slots[slot].slide1 == bank.slots[slot].slide1);
          assert(decoded.slots[slot].slide2 == bank.slots[slot].slide2);
        }
      }
    }
  }

  // Exhaustive slot sequencing: skip empty slots and wrap, including one slot.
  for (unsigned occupied = 1; occupied <= 65535; ++occupied) {
    bank.occupied = uint16_t(occupied);
    for (int current = 0; current < 16; ++current) {
      int expected = current;
      do { expected = (expected + 1) % 16; } while (!(occupied & (1U << expected)));
      assert(nextScalePreset(bank, current) == expected);
    }
  }
  bank.occupied = 0;
  assert(nextScalePreset(bank, 0) == -1);
  assert(!presetOccupied(bank, 16));

  // Every single-bit error must be rejected without changing the destination.
  bank.occupied = 5;
  encodePresetBank(bank, bytes);
  for (int bit = 0; bit < PRESET_BANK_BYTES * 8; ++bit) {
    uint8_t corrupted[PRESET_BANK_BYTES];
    std::memcpy(corrupted, bytes, sizeof bytes);
    corrupted[bit / 8] ^= 1U << (bit % 8);
    ScalePresetBank untouched = {};
    untouched.occupied = 8;
    untouched.slots[3] = {1, 2, 3, 4};
    assert(!decodePresetBank(corrupted, untouched));
    assert(untouched.occupied == 8 && untouched.slots[3].channel1 == 1 &&
           untouched.slots[3].channel2 == 2 && untouched.slots[3].octave1 == 3 &&
           untouched.slots[3].octave2 == 4);
  }
  ScalePresetBank decoded = {};
  // Even with a valid checksum, reject every out-of-range octave in either channel.
  for (uint8_t invalid = 5; invalid <= 15; ++invalid) {
    bank.slots[0].octave1 = invalid;
    encodePresetBank(bank, bytes);
    assert(!decodePresetBank(bytes, decoded));
    bank.slots[0].octave1 = 2;
    bank.slots[15].octave2 = invalid;
    encodePresetBank(bank, bytes);
    assert(!decodePresetBank(bytes, decoded));
    bank.slots[15].octave2 = 2;
  }
  bank.slots[0] = {0, 0, 2, 2}; // Empty scales are legal in an occupied slot.
  encodePresetBank(bank, bytes);
  assert(decodePresetBank(bytes, decoded));
  int table[QUANTIZER_TABLE_SIZE];
  unpackScale(decoded.slots[0].channel1, notes);
  uint8_t count = buildQuantizerTable(notes, table);
  assert(quantizeCV(196, table, count, 2, 819) == 819);

  // Import version 1 without losing scales; use startup octave values for all slots.
  encodeLegacyBank(bank, bytes);
  assert(decodePresetBank(bytes, decoded));
  assert(decoded.slots[0].octave1 == 2 && decoded.slots[0].octave2 == 2);
  for (uint8_t octave1 = 0; octave1 <= 4; ++octave1) {
    for (uint8_t octave2 = 0; octave2 <= 4; ++octave2) {
      assert(decodePresetBank(bytes, decoded, octave1, octave2));
      assert(decoded.occupied == bank.occupied);
      for (int slot = 0; slot < 16; ++slot) {
        assert(decoded.slots[slot].channel1 == bank.slots[slot].channel1);
        assert(decoded.slots[slot].channel2 == bank.slots[slot].channel2);
        assert(decoded.slots[slot].octave1 == octave1 && decoded.slots[slot].octave2 == octave2);
      }
      uint8_t upgraded[PRESET_BANK_BYTES];
      encodePresetBank(decoded, upgraded);
      assert(upgraded[2] == 3);
      ScalePresetBank reloaded = {};
      assert(decodePresetBank(upgraded, reloaded));
      for (int slot = 0; slot < 16; ++slot) {
        assert(reloaded.slots[slot].channel1 == decoded.slots[slot].channel1);
        assert(reloaded.slots[slot].channel2 == decoded.slots[slot].channel2);
        assert(reloaded.slots[slot].octave1 == octave1 && reloaded.slots[slot].octave2 == octave2);
        assert(reloaded.slots[slot].slide1 == 0 && reloaded.slots[slot].slide2 == 0);
      }
    }
  }
  assert(!decodePresetBank(bytes, decoded, 5, 2));
  assert(!decodePresetBank(bytes, decoded, 2, 5));
  bytes[6] |= 0x10; // Old-format scale words must have zero high bits.
  updateChecksum(bytes, LEGACY_PRESET_BANK_BYTES);
  assert(!decodePresetBank(bytes, decoded));
  bytes[2] = 4; updateChecksum(bytes, LEGACY_PRESET_BANK_BYTES);
  assert(!decodePresetBank(bytes, decoded)); // Unknown version is not guessed.
  // Version 2 restores its octave fields and starts every slide mask disabled.
  uint8_t version2[LEGACY_PRESET_BANK_BYTES];
  bank.slots[0] = {0x091, 0x204, 1, 4, 1, 4};
  encodeLegacyBank(bank, version2, 2);
  assert(decodePresetBank(version2, decoded));
  assert(decoded.slots[0].channel1 == 0x091 && decoded.slots[0].channel2 == 0x204);
  assert(decoded.slots[0].octave1 == 1 && decoded.slots[0].octave2 == 4);
  for (int slot = 0; slot < 16; ++slot)
    assert(decoded.slots[slot].slide1 == 0 && decoded.slots[slot].slide2 == 0);
  // Reject slide bits outside the enabled scale and outside the twelve-note mask.
  bank.slots[0].slide1 = 2;
  encodePresetBank(bank, bytes);
  assert(!decodePresetBank(bytes, decoded));
  bank.slots[0].slide1 = 1;
  bank.slots[0].slide2 = 0x1000;
  encodePresetBank(bank, bytes);
  assert(!decodePresetBank(bytes, decoded));
  bank.slots[0].slide2 = 4;
  encodePresetBank(bank, bytes);
  bytes[3] = bytes[4] = 0; updateChecksum(bytes);
  assert(!decodePresetBank(bytes, decoded)); // Never load a bank with no occupied slots.

  PresetAdvanceInput input;
  input.begin(false, 0);
  assert(input.transition(true, 20000));
  assert(!input.transition(true, 1000000)); // Held HIGH cannot repeat.
  assert(!input.transition(false, 1000001));
  assert(!input.transition(true, 1001000)); // Release bounce rejected.
  assert(!input.transition(false, 1002000));
  assert(!input.transition(true, 1003000));
  assert(!input.transition(false, 1004000));
  assert(input.transition(true, 1024000)); // Stable LOW rearms the next press.
  input.begin(true, 0);
  assert(!input.transition(true, 1000000)); // HIGH at startup does not load a slot.
  assert(!input.transition(false, 1000001));
  assert(input.transition(true, 1020001));
  input.begin(false, 0xFFFFF000U);
  assert(input.transition(true, uint32_t(0xFFFFF000U + 20000U))); // micros wrap.

  std::puts("PASS: all 4096 scale masks x 25 octave pairs with slide masks, versions 1/2 migration, slide/octave validation, 16-slot sequencing, CRC corruption detection and preset input timing.");
}
