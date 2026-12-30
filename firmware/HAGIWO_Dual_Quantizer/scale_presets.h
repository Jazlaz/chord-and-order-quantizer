#ifndef SCALE_PRESETS_H
#define SCALE_PRESETS_H

#include <stdint.h>

static const uint8_t SCALE_PRESET_COUNT = 16;
// Version 3 adds two 12-bit slide masks per slot. Versions 1/2 remain readable.
static const uint8_t LEGACY_PRESET_BANK_BYTES = 5 + SCALE_PRESET_COUNT * 4 + 2;
static const uint8_t PRESET_BANK_BYTES = 5 + SCALE_PRESET_COUNT * 8 + 2;
static const uint8_t PRESET_FORMAT_VERSION = 3;
static const uint32_t PRESET_LOW_REARM_US = 20000;

struct ScalePreset {
  uint16_t channel1;
  uint16_t channel2;
  uint8_t octave1;
  uint8_t octave2;
  uint16_t slide1;
  uint16_t slide2;
};

struct ScalePresetBank {
  uint16_t occupied;
  ScalePreset slots[SCALE_PRESET_COUNT];
};

inline uint16_t packScale(const bool *notes) {
  uint16_t mask = 0;
  for (uint8_t n = 0; n < 12; ++n) {
    if (notes[n]) mask |= uint16_t(1U << n);
  }
  return mask;
}

inline void unpackScale(uint16_t mask, bool *notes) {
  for (uint8_t n = 0; n < 12; ++n) notes[n] = (mask & (1U << n)) != 0;
}

inline bool presetOccupied(const ScalePresetBank &bank, uint8_t slot) {
  return slot < SCALE_PRESET_COUNT && (bank.occupied & (1U << slot)) != 0;
}

inline int nextScalePreset(const ScalePresetBank &bank, uint8_t current) {
  for (uint8_t step = 1; step <= SCALE_PRESET_COUNT; ++step) {
    uint8_t slot = (current + step) % SCALE_PRESET_COUNT;
    if (presetOccupied(bank, slot)) return slot;
  }
  return -1;
}

inline uint16_t presetChecksum(const uint8_t *bytes, uint8_t length) {
  uint16_t crc = 0xFFFF;
  for (uint8_t n = 0; n < length; ++n) {
    crc ^= uint16_t(bytes[n]) << 8;
    for (uint8_t bit = 0; bit < 8; ++bit) {
      crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x1021) : uint16_t(crc << 1);
    }
  }
  return crc;
}

inline void encodePresetBank(const ScalePresetBank &bank, uint8_t *bytes) {
  bytes[0] = 'S';
  bytes[1] = 'P';
  bytes[2] = PRESET_FORMAT_VERSION;
  bytes[3] = uint8_t(bank.occupied);
  bytes[4] = uint8_t(bank.occupied >> 8);
  for (uint8_t slot = 0; slot < SCALE_PRESET_COUNT; ++slot) {
    uint8_t offset = 5 + slot * 8;
    uint16_t channel1 = bank.slots[slot].channel1 | (uint16_t(bank.slots[slot].octave1) << 12);
    uint16_t channel2 = bank.slots[slot].channel2 | (uint16_t(bank.slots[slot].octave2) << 12);
    bytes[offset] = uint8_t(channel1);
    bytes[offset + 1] = uint8_t(channel1 >> 8);
    bytes[offset + 2] = uint8_t(channel2);
    bytes[offset + 3] = uint8_t(channel2 >> 8);
    bytes[offset + 4] = uint8_t(bank.slots[slot].slide1);
    bytes[offset + 5] = uint8_t(bank.slots[slot].slide1 >> 8);
    bytes[offset + 6] = uint8_t(bank.slots[slot].slide2);
    bytes[offset + 7] = uint8_t(bank.slots[slot].slide2 >> 8);
  }
  uint16_t crc = presetChecksum(bytes, PRESET_BANK_BYTES - 2);
  bytes[PRESET_BANK_BYTES - 2] = uint8_t(crc);
  bytes[PRESET_BANK_BYTES - 1] = uint8_t(crc >> 8);
}

inline bool decodePresetBank(const uint8_t *bytes, ScalePresetBank &bank,
                             uint8_t legacyOctave1 = 2, uint8_t legacyOctave2 = 2) {
  if (bytes[0] != 'S' || bytes[1] != 'P' ||
      (bytes[2] != 1 && bytes[2] != 2 && bytes[2] != PRESET_FORMAT_VERSION)) return false;
  bool scaleOnly = bytes[2] == 1;
  bool hasSlides = bytes[2] == PRESET_FORMAT_VERSION;
  uint8_t length = hasSlides ? PRESET_BANK_BYTES : LEGACY_PRESET_BANK_BYTES;
  if (scaleOnly && (legacyOctave1 > 4 || legacyOctave2 > 4)) return false;
  uint16_t storedCRC = bytes[length - 2] | (uint16_t(bytes[length - 1]) << 8);
  if (storedCRC != presetChecksum(bytes, length - 2)) return false;
  ScalePresetBank candidate = {};
  candidate.occupied = bytes[3] | (uint16_t(bytes[4]) << 8);
  if (candidate.occupied == 0) return false;
  for (uint8_t slot = 0; slot < SCALE_PRESET_COUNT; ++slot) {
    uint8_t offset = 5 + slot * (hasSlides ? 8 : 4);
    uint16_t channel1 = bytes[offset] | (uint16_t(bytes[offset + 1]) << 8);
    uint16_t channel2 = bytes[offset + 2] | (uint16_t(bytes[offset + 3]) << 8);
    if (scaleOnly && ((channel1 | channel2) & 0xF000)) return false;
    candidate.slots[slot].channel1 = channel1 & 0x0FFF;
    candidate.slots[slot].channel2 = channel2 & 0x0FFF;
    candidate.slots[slot].octave1 = scaleOnly ? legacyOctave1 : uint8_t(channel1 >> 12);
    candidate.slots[slot].octave2 = scaleOnly ? legacyOctave2 : uint8_t(channel2 >> 12);
    if (candidate.slots[slot].octave1 > 4 || candidate.slots[slot].octave2 > 4) return false;
    if (hasSlides) {
      uint16_t slide1 = bytes[offset + 4] | (uint16_t(bytes[offset + 5]) << 8);
      uint16_t slide2 = bytes[offset + 6] | (uint16_t(bytes[offset + 7]) << 8);
      if ((slide1 & ~candidate.slots[slot].channel1) ||
          (slide2 & ~candidate.slots[slot].channel2)) return false;
      candidate.slots[slot].slide1 = slide1;
      candidate.slots[slot].slide2 = slide2;
    }
  }
  bank = candidate;
  return true;
}

// Called on pin changes. A held HIGH never repeats, and release/press bounce
// cannot advance again until the input has stayed LOW for 20 ms.
struct PresetAdvanceInput {
  bool high;
  uint32_t lowStarted;

  void begin(bool initialHigh, uint32_t now) volatile {
    high = initialHigh;
    lowStarted = now;
  }

  bool transition(bool newHigh, uint32_t now) volatile {
    if (newHigh == high) return false;
    high = newHigh;
    if (!newHigh) {
      lowStarted = now;
      return false;
    }
    return uint32_t(now - lowStarted) >= PRESET_LOW_REARM_US;
  }
};

#endif
