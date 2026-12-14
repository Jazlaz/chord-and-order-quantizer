#include "../firmware/HAGIWO_Dual_Quantizer/quantizer_logic.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

// Independent reference: scan allowed semitones directly, without a table.
float reference(float input, const bool *notes, int octave, float previous) {
  int best = -1;
  float distance = std::numeric_limits<float>::infinity();
  for (int j = 0; j <= 62; ++j) {
    if (!notes[j % 12]) continue;
    float next = std::fabs(input - (17 * j - 8));
    if (next <= distance) {
      distance = next;
      best = j;
    }
  }
  if (best < 0) return previous;
  float output = (best + (octave - 2) * 12) * 68.25f;
  return output < 0 ? 0 : output > 4095 ? 4095 : output;
}

int main() {
  struct GuardedTable {
    int before;
    int values[QUANTIZER_TABLE_SIZE];
    int after;
  } table = {1234567, {}, 7654321};
  bool notes[12];
  unsigned long checks = 0;

  // All 4096 scales, rebuilding the same memory to expose stale entries.
  for (int mask = 4095; mask >= 0; --mask) {
    for (int n = 0; n < 12; ++n) notes[n] = (mask & (1 << n)) != 0;
    uint8_t count = buildQuantizerTable(notes, table.values);
    assert(table.before == 1234567 && table.after == 7654321);
    int expectedCount = 0;
    for (int n = 0; n <= 62; ++n) {
      if (notes[n % 12]) assert(table.values[expectedCount++] == 17 * n - 8);
    }
    assert(count == expectedCount);
    for (int n = count; n < QUANTIZER_TABLE_SIZE; ++n) assert(table.values[n] == 0);

    // Half-count steps include all note boundaries and tie midpoints.
    for (int half = -32; half <= 2200; ++half) {
      float input = half * 0.5f;
      assert(quantizeCV(input, table.values, count, 2, 819.0f) ==
             reference(input, notes, 2, 819.0f));
      ++checks;
    }
    // Every octave setting at both endpoints and throughout the input range.
    for (int octave = 0; octave <= 4; ++octave) {
      for (int input = -100; input <= 1200; input += 17) {
        assert(quantizeCV((float)input, table.values, count, octave, 2047.5f) ==
               reference((float)input, notes, octave, 2047.5f));
        ++checks;
      }
    }
  }

  // Empty tables must not be dereferenced; a one-entry table needs no neighbour.
  assert(quantizeCV(500, nullptr, 0, 2, 1365) == 1365);
  int single[] = {17 * 7 - 8};
  assert(quantizeCV(-100, single, 1, 2, 0) == 7 * 68.25f);
  assert(quantizeCV(5000, single, 1, 2, 0) == 7 * 68.25f);

  // Change scale at fixed CV: the result must reflect the new table immediately.
  for (int n = 0; n < 12; ++n) notes[n] = n == 0;
  uint8_t count = buildQuantizerTable(notes, table.values);
  float output = quantizeCV(196, table.values, count, 2, 0);
  assert(output == 12 * 68.25f);
  for (int n = 0; n < 12; ++n) notes[n] = n == 2;
  count = buildQuantizerTable(notes, table.values);
  assert(quantizeCV(196, table.values, count, 2, output) == 14 * 68.25f);

  std::printf("PASS: %lu pitch checks across all 4096 scales; bounds guards, stale entries, ties, endpoints, octave clipping, empty/single-entry tables, and fixed-CV scale changes.\n", checks);
}
