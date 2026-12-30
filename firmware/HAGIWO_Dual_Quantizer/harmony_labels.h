#ifndef HARMONY_LABELS_H
#define HARMONY_LABELS_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

static const char * const HARMONY_ROOT_NAMES[12] = {
  "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

inline uint8_t pitchClassCount(uint16_t mask) {
  mask &= 0x0FFF;
  uint8_t count = 0;
  while (mask) {
    count += mask & 1;
    mask >>= 1;
  }
  return count;
}

inline uint16_t transposePitchClasses(uint16_t mask, uint8_t root) {
  root %= 12;
  mask &= 0x0FFF;
  return uint16_t(((uint32_t(mask) << root) | (mask >> (12 - root))) & 0x0FFF);
}

struct ChordPattern {
  uint16_t intervals;
  const char *suffix;
};

// Every enabled pitch class must belong to the complete pattern. No added or
// omitted notes are silently assumed. Order chooses a stable label for aliases.
static const ChordPattern CHORD_PATTERNS[] = {
  {(1<<0)|(1<<4)|(1<<7), ""},
  {(1<<0)|(1<<3)|(1<<7), "m"},
  {(1<<0)|(1<<3)|(1<<6), "dim"},
  {(1<<0)|(1<<4)|(1<<8), "+"},
  {(1<<0)|(1<<2)|(1<<7), "sus2"},
  {(1<<0)|(1<<5)|(1<<7), "sus4"},
  {(1<<0)|(1<<4)|(1<<7)|(1<<11), "M7"},
  {(1<<0)|(1<<4)|(1<<8)|(1<<11), "M7#5"},
  {(1<<0)|(1<<4)|(1<<7)|(1<<10), "7"},
  {(1<<0)|(1<<3)|(1<<7)|(1<<10), "m7"},
  {(1<<0)|(1<<3)|(1<<7)|(1<<11), "mM7"},
  {(1<<0)|(1<<3)|(1<<6)|(1<<10), "m7b5"},
  {(1<<0)|(1<<3)|(1<<6)|(1<<9), "dim7"},
  {(1<<0)|(1<<4)|(1<<7)|(1<<9), "6"},
  {(1<<0)|(1<<3)|(1<<7)|(1<<9), "m6"},
  {(1<<0)|(1<<2)|(1<<4)|(1<<7), "add9"},
  {(1<<0)|(1<<2)|(1<<4)|(1<<7)|(1<<11), "M9"},
  {(1<<0)|(1<<2)|(1<<4)|(1<<7)|(1<<10), "9"},
  {(1<<0)|(1<<2)|(1<<3)|(1<<7)|(1<<10), "m9"},
  {(1<<0)|(1<<2)|(1<<4)|(1<<5)|(1<<7)|(1<<10), "11"},
  {(1<<0)|(1<<2)|(1<<3)|(1<<5)|(1<<7)|(1<<10), "m11"},
  {(1<<0)|(1<<4)|(1<<6)|(1<<10), "7b5"},
  {(1<<0)|(1<<4)|(1<<8)|(1<<10), "7#5"},
};

inline void formatChordLabel(uint16_t mask, char *label, size_t capacity) {
  if (!capacity) return;
  label[0] = '\0';
  mask &= 0x0FFF;
  uint8_t count = pitchClassCount(mask);
  if (count < 3) return;

  for (const ChordPattern &pattern : CHORD_PATTERNS) {
    for (uint8_t root = 0; root < 12; ++root) {
      if (transposePitchClasses(pattern.intervals, root) != mask) continue;
      snprintf(label, capacity, "%s%s", HARMONY_ROOT_NAMES[root], pattern.suffix);
      return;
    }
  }
}

inline int8_t primaryChordRoot(uint16_t mask) {
 uint8_t count = pitchClassCount(mask);
 if (count < 3 || count > 6) return -1;
 for (const ChordPattern &pattern : CHORD_PATTERNS) {
   for (uint8_t root = 0; root < 12; ++root) {
     if (transposePitchClasses(pattern.intervals, root) == mask) return root;
   }
 }
 return -1;
}

inline int scaleTonicEvidence(uint16_t channel, uint8_t root, uint8_t third) {
 uint8_t count = pitchClassCount(channel);
 if (count < 2 || count > 5) return 0;
 uint16_t rootAndThird = transposePitchClasses((1<<0) | (1<<third), root);
 if ((channel & rootAndThird) != rootAndThird) return 0;
 uint16_t tonicTriad = rootAndThird | (1U << ((root + 7) % 12));
 if ((channel & tonicTriad) != tonicTriad) return 6;
 if (count == 3) return 30;
 if (count == 4) return 18;
 return 12;
}

inline void formatCombinedScaleLabel(uint16_t channel1, uint16_t channel2,
                                     char *label, size_t capacity) {
 if (!capacity) return;
 label[0] = '\0';
 channel1 &= 0x0FFF;
 channel2 &= 0x0FFF;
 uint16_t mask = channel1 | channel2;
 // Count distinct enabled notes across both channels, not duplicate selections.
 if (pitchClassCount(mask) < 5) return;
 if (mask == 0x0FFF) {
   snprintf(label, capacity, "Chromatic");
   return;
 }
 const uint16_t wholeTone = (1<<0)|(1<<2)|(1<<4)|(1<<6)|(1<<8)|(1<<10);
 const uint16_t octatonic = (1<<0)|(1<<2)|(1<<3)|(1<<5)|(1<<6)|(1<<8)|(1<<9)|(1<<11);
 for (uint8_t root = 0; root < 12; ++root) {
   if (mask == transposePitchClasses(wholeTone, root)) {
     snprintf(label, capacity, "Whole tone");
     return;
   }
   if (mask == transposePitchClasses(octatonic, root)) {
     snprintf(label, capacity, "Octatonic");
     return;
   }
 }

 struct ScalePattern {
   uint16_t intervals;
   const char *name;
   uint8_t third;
   uint8_t prior;
   bool allowIncomplete;
 };
 static const ScalePattern patterns[] = {
   {(1<<0)|(1<<2)|(1<<4)|(1<<5)|(1<<7)|(1<<9)|(1<<11), "major", 4, 4, true},
   {(1<<0)|(1<<2)|(1<<3)|(1<<5)|(1<<7)|(1<<8)|(1<<10), "minor", 3, 3, true},
   // Relative major/minor pentatonics share their notes; use the minor name.
   {(1<<0)|(1<<3)|(1<<5)|(1<<7)|(1<<10), "min pent", 3, 3, false},
   {(1<<0)|(1<<2)|(1<<3)|(1<<5)|(1<<7)|(1<<8)|(1<<11), "harm min", 3, 2, false},
   {(1<<0)|(1<<2)|(1<<3)|(1<<5)|(1<<7)|(1<<9)|(1<<11), "mel min", 3, 2, false},
   {(1<<0)|(1<<3)|(1<<5)|(1<<6)|(1<<7)|(1<<10), "blues", 3, 2, false},
 };

 int8_t chordRoot1 = primaryChordRoot(channel1);
 int8_t chordRoot2 = primaryChordRoot(channel2);
 int bestScore = -1;
 const ScalePattern *bestPattern = nullptr;
 uint8_t bestRoot = 0;
 bool tied = false;
 for (const ScalePattern &pattern : patterns) {
   for (uint8_t root = 0; root < 12; ++root) {
     uint16_t candidate = transposePitchClasses(pattern.intervals, root);
     bool exact = mask == candidate;
     // Infer missing degrees of common major/minor keys, while retaining every
     // enabled note. An exact named collection has priority over completion.
     if (!exact && (!pattern.allowIncomplete || (mask & candidate) != mask)) continue;
     int score = (exact ? 1000 : 0) + pattern.prior;
     score += scaleTonicEvidence(channel1, root, pattern.third);
     score += scaleTonicEvidence(channel2, root, pattern.third);
     if (mask & (1U << root)) score += 2;
     if (chordRoot1 == root) score += 8;
     if (chordRoot2 == root) score += 8;
     if (score > bestScore) {
       bestScore = score;
       bestPattern = &pattern;
       bestRoot = root;
       tied = false;
     } else if (score == bestScore) {
       tied = true;
     }
   }
 }
 // A useful winner is shown directly, without ambiguity text or question marks.
 // Leave the field empty when evidence cannot select between tied candidates.
 if (bestPattern && !tied)
   snprintf(label, capacity, "%s %s", HARMONY_ROOT_NAMES[bestRoot], bestPattern->name);
}

#endif
