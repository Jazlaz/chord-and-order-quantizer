#ifndef CV_SLIDE_H
#define CV_SLIDE_H

#include "quantizer_logic.h"

inline float cvMagnitude(float value) { return value < 0 ? -value : value; }
inline float limitPitchDAC(float value) {
  return value < 0 ? 0 : (value > 4095 ? 4095 : value);
}

// Measure recent net input movement, not the absolute value of each noisy ADC
// step. Sampling every 2 ms gives about 14 ms of history without blocking I/O.
struct InputCVSpeed {
  float samples[8] = {};
  uint32_t times[8] = {};
  uint8_t head = 0, count = 0;
  uint32_t lastSample = 0;

  void observe(float input, uint32_t now) {
    if (count && uint32_t(now - lastSample) > 100000) count = head = 0;
    if (count && uint32_t(now - lastSample) < 2000) return;
    samples[head] = input;
    times[head] = now;
    head = (head + 1) % 8;
    if (count < 8) ++count;
    lastSample = now;
  }

  float perMicrosecond(float input, uint32_t now) const {
    for (uint8_t n = 0; n < count; ++n) {
      uint8_t index = (head + 8 - count + n) % 8;
      uint32_t elapsed = now - times[index];
      if (elapsed && elapsed <= 100000)
        return cvMagnitude(input - samples[index]) / float(elapsed);
    }
    return 0;
  }
};

static const uint32_t MIN_SLIDE_US = 2000;
static const uint32_t MAX_SLIDE_US = 10000000;

struct CVSlideRamp {
  float start = 0, target = 0;
  uint32_t started = 0, duration = 0;

  float value(uint32_t now) const {
    uint32_t elapsed = now - started;
    if (!duration || elapsed >= duration) return target;
    return start + (target - start) * (float(elapsed) / float(duration));
  }

  void snap(float pitch) {
    start = target = limitPitchDAC(pitch);
    duration = 0;
  }

  void glideTo(float pitch, float inputSpeed, uint32_t now) {
    float current = value(now);
    target = limitPitchDAC(pitch);
    start = current;
    started = now;
    if (start == target) { duration = 0; return; }
    // The existing calibration is 17 input units and 68.25 DAC counts/semitone.
    float speedDAC = inputSpeed * (68.25f / 17.0f);
    float time = speedDAC > 0 ? cvMagnitude(target - start) / speedDAC : MAX_SLIDE_US;
    duration = time < MIN_SLIDE_US ? MIN_SLIDE_US :
               (time > MAX_SLIDE_US ? MAX_SLIDE_US : uint32_t(time));
  }
};

struct SlideQuantizer {
  InputCVSpeed inputSpeed;
  CVSlideRamp ramp;
  int sourceNote = -1; // Unclipped table note; pitch class survives octave clipping.
  float target = 0;

  float process(float input, const int *table, uint8_t count, int octave,
                uint16_t slideMask, uint32_t now, bool force, float previousOutput,
                bool updateTarget = true) {
    inputSpeed.observe(input, now);
    // Sample mode keeps observing live input speed and finishing its current
    // glide, but only a clock pulse is allowed to select a new target.
    if (!updateTarget) return ramp.value(now);
    int next = nearestQuantizerSemitone(input, table, count);
    if (next < 0) {
      sourceNote = -1;
      ramp.snap(previousOutput); // Clearing a scale also stops an ongoing glide.
      target = ramp.target;
      return target;
    }

    if (!force && sourceNote >= 0 && next != sourceNote) {
      // Small boundary hysteresis rejects ADC jitter. Re-evaluating every loop
      // still detects slow ramps whose individual ADC steps are below 10 units.
      float boundary = (17.0f * (sourceNote + next) - 16.0f) / 2.0f;
      if ((next > sourceNote && input < boundary + 0.75f) ||
          (next < sourceNote && input > boundary - 0.75f)) next = sourceNote;
    }
    float pitch = limitPitchDAC((next + (octave - 2) * 12) * 68.25f);
    if (force || sourceNote < 0) {
      ramp.snap(pitch); // Startup, preset recall and editing re-establish pitch.
    } else if (next != sourceNote || pitch != target) {
      bool slide = (slideMask & (1U << (sourceNote % 12))) != 0;
      if (slide) ramp.glideTo(pitch, inputSpeed.perMicrosecond(input, now), now);
      else ramp.snap(pitch);
    }
    sourceNote = next;
    target = pitch;
    return ramp.value(now);
  }
};

#endif
