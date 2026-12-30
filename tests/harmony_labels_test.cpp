#include "../firmware/HAGIWO_Dual_Quantizer/harmony_labels.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

uint16_t pitches(std::initializer_list<int> notes) {
  uint16_t mask = 0;
  for (int note : notes) mask |= 1U << note;
  return mask;
}

void chord(std::initializer_list<int> notes, const char *expected) {
  char label[8];
  formatChordLabel(pitches(notes), label, sizeof label);
  assert(std::strcmp(label, expected) == 0);
}

void scale(std::initializer_list<int> channel1, std::initializer_list<int> channel2,
           const char *expected) {
  char label[12];
  formatCombinedScaleLabel(pitches(channel1), pitches(channel2), label, sizeof label);
  if (std::strcmp(label, expected) != 0)
    std::fprintf(stderr, "Scale %03x + %03x: expected '%s', got '%s'\n",
                 pitches(channel1), pitches(channel2), expected, label);
  assert(std::strcmp(label, expected) == 0);
}

int main() {
  chord({}, "");
  chord({0, 4}, "");
  chord({0, 4, 7}, "C");
  chord({0, 3, 7}, "Cm");
  chord({2, 5, 8}, "Ddim");
  chord({0, 4, 7, 11}, "CM7");
  chord({0, 4, 8, 11}, "CM7#5");
  chord({7, 11, 2, 5}, "G7");
  chord({0, 3, 7, 10}, "Cm7"); // Same pitch classes also form Eb6.
  chord({0, 4, 7, 9}, "Am7");  // Also C6, with a different assumed root.
  chord({1, 4, 7, 11}, "C#m7b5");
  chord({0, 4, 8}, "C+");
  chord({0, 2, 4, 7}, "Cadd9");
  chord({0, 1, 2}, "");
  chord({0, 1, 2, 3}, "");
  chord({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, "");

  // Infer missing scale degrees using the chords on each channel.
  scale({0, 4, 7}, {2, 11}, "C major");
  scale({2, 11}, {0, 4, 7}, "C major");
  scale({9, 0, 4}, {11, 2}, "A minor");
  scale({2, 5, 9}, {4, 0}, "D minor");
  scale({0, 4, 7, 11}, {2, 5, 9}, "C major");
  scale({0, 2, 4, 5, 7, 9, 11}, {0, 4, 7}, "C major");
  scale({0, 2, 4, 5, 7, 9, 11}, {9, 0, 4}, "A minor");
  // Without a chord suggesting a tonic, prefer the relative major.
  scale({9, 11, 0, 2, 4, 5, 7}, {}, "C major");
  scale({0, 2, 4, 7, 9}, {}, "A min pent");
  scale({0, 2, 4, 7, 9}, {9, 0, 4}, "A min pent");
  scale({0, 4, 7}, {2, 9}, "A min pent");
  scale({0, 2, 3, 5, 7, 8, 11}, {}, "C harm min");
  scale({0, 2, 3, 5, 7, 9, 11}, {}, "C mel min");
  scale({0, 3, 5, 6, 7, 10}, {}, "C blues");
  scale({0, 2, 4, 6, 8, 10}, {}, "Whole tone");
  scale({0, 2, 3, 5, 6, 8, 9, 11}, {}, "Octatonic");
  scale({0, 4, 7}, {}, "");
  scale({0, 4, 7, 11}, {0, 4, 7}, ""); // Only four distinct notes.
  scale({0, 4, 7}, {2}, "");
  scale({0, 2, 4, 5, 7, 11}, {}, "C major");
  scale({0, 4, 8}, {}, ""); // No compatible major/minor guess.
  scale({0}, {7}, "");
  scale({0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, "");
  scale({0, 1, 2, 3, 4, 5}, {6, 7, 8, 9, 10, 11}, "Chromatic");

  for (uint16_t mask = 0; mask < 4096; ++mask) {
    char chordLabel[8], scaleLabel[12];
    formatChordLabel(mask, chordLabel, sizeof chordLabel);
    formatCombinedScaleLabel(mask, mask, scaleLabel, sizeof scaleLabel);
    assert(std::strlen(chordLabel) <= 7 && std::strlen(scaleLabel) <= 11);
    assert(std::strchr(chordLabel, '?') == nullptr);
    assert(std::strstr(chordLabel, "notes") == nullptr);
    assert(std::strstr(scaleLabel, "Ambiguous") == nullptr);
    assert(std::strstr(scaleLabel, "Custom") == nullptr);
    assert(std::strchr(scaleLabel, '?') == nullptr);
    assert(std::strcmp(scaleLabel, "--") != 0);
    if (pitchClassCount(mask) < 3 || pitchClassCount(mask) > 6)
      assert(chordLabel[0] == '\0');
    if (pitchClassCount(mask) < 5) assert(scaleLabel[0] == '\0');
    char small[3] = {'x', 'x', 'x'};
    formatChordLabel(mask, small + 1, 1);
    assert(small[0] == 'x' && small[1] == '\0' && small[2] == 'x');
    formatCombinedScaleLabel(mask, mask, small + 1, 1);
    assert(small[0] == 'x' && small[1] == '\0' && small[2] == 'x');
    for (uint8_t root = 0; root < 12; ++root) {
      uint16_t expected = 0;
      for (uint8_t note = 0; note < 12; ++note)
        if (mask & (1U << note)) expected |= 1U << ((note + root) % 12);
      assert(transposePitchClasses(mask, root) == expected);
    }
  }
  // Every major and minor triad is named at its actual root after transposition.
  for (uint8_t root = 0; root < 12; ++root) {
    char actual[8], expected[8];
    snprintf(expected, sizeof expected, "%s", HARMONY_ROOT_NAMES[root]);
    formatChordLabel(transposePitchClasses(pitches({0,4,7}), root), actual, sizeof actual);
    assert(std::strcmp(actual, expected) == 0);
    snprintf(expected, sizeof expected, "%sm", HARMONY_ROOT_NAMES[root]);
    formatChordLabel(transposePitchClasses(pitches({0,3,7}), root), actual, sizeof actual);
    assert(std::strcmp(actual, expected) == 0);
    snprintf(expected, sizeof expected, "%sM7#5", HARMONY_ROOT_NAMES[root]);
    formatChordLabel(transposePitchClasses(pitches({0,4,8,11}), root), actual, sizeof actual);
    assert(std::strcmp(actual, expected) == 0);
    char scaleLabel[12], expectedScale[12];
    snprintf(expectedScale, sizeof expectedScale, "%s major", HARMONY_ROOT_NAMES[root]);
    uint16_t channel1 = transposePitchClasses(pitches({0,4,7}), root);
    uint16_t channel2 = transposePitchClasses(pitches({2,11}), root);
    formatCombinedScaleLabel(channel1, channel2, scaleLabel, sizeof scaleLabel);
    assert(std::strcmp(scaleLabel, expectedScale) == 0);
    formatCombinedScaleLabel(channel2, channel1, scaleLabel, sizeof scaleLabel);
    assert(std::strcmp(scaleLabel, expectedScale) == 0);
    // Even a major triad keeps the relative-minor pentatonic naming preference.
    snprintf(expectedScale, sizeof expectedScale, "%s min pent", HARMONY_ROOT_NAMES[(root + 9) % 12]);
    channel2 = transposePitchClasses(pitches({2,9}), root);
    formatCombinedScaleLabel(channel1, channel2, scaleLabel, sizeof scaleLabel);
    assert(std::strcmp(scaleLabel, expectedScale) == 0);
    formatCombinedScaleLabel(channel2, channel1, scaleLabel, sizeof scaleLabel);
    assert(std::strcmp(scaleLabel, expectedScale) == 0);
  }
  std::puts("PASS: chord/scale fixtures, chord-weighted scale guesses, channel symmetry, all 4096 masks, transpositions and bounded labels.");
}
