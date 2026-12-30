#ifndef QUANTIZER_LOGIC_H
#define QUANTIZER_LOGIC_H

#include <stdint.h>

// Preserve the original input calibration: notes 0..62 at 17*j - 8.
static const uint8_t QUANTIZER_TABLE_SIZE = 63;

inline uint8_t buildQuantizerTable(const bool *notes, int *table) {
  uint8_t count = 0;
  for (uint8_t j = 0; j < QUANTIZER_TABLE_SIZE; ++j) {
    if (notes[j % 12]) {
      table[count++] = 17 * j - 8;
    }
  }
  // Clear old notes as well, although the search uses only count entries.
  for (uint8_t j = count; j < QUANTIZER_TABLE_SIZE; ++j) {
    table[j] = 0;
  }
  return count;
}

inline int nearestQuantizerSemitone(float input, const int *table, uint8_t count) {
  if (count == 0) {
    return -1;
  }

  uint8_t chosen = 0;
  if (input >= table[count - 1]) {
    chosen = count - 1;
  } else if (input > table[0]) {
    // Every comparison has a valid lower AND upper entry.
    for (uint8_t upper = 1; upper < count; ++upper) {
      if (input < table[upper]) {
        float lowerDistance = input - table[upper - 1];
        float upperDistance = table[upper] - input;
        // Preserve the original preference for the higher note on a tie.
        chosen = (lowerDistance >= upperDistance) ? upper : upper - 1;
        break;
      }
    }
  }

  return (table[chosen] + 8) / 17;
}

inline float quantizeCV(float input, const int *table, uint8_t count,
                        int octaveSetting, float previousOutput) {
  int semitone = nearestQuantizerSemitone(input, table, count);
  if (semitone < 0) return previousOutput; // Empty scale: hold the last pitch.
  float output = (semitone + (octaveSetting - 2) * 12) * 68.25f;
  if (output < 0.0f) return 0.0f;
  if (output > 4095.0f) return 4095.0f;
  return output;
}

#endif
