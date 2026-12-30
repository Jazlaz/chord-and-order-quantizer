#include "../firmware/HAGIWO_Dual_Quantizer/cv_slide.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

bool close(float a, float b, float tolerance = 0.02f) {
  return std::fabs(a - b) <= tolerance;
}

uint32_t rampDuration(uint32_t interval) {
  bool notes[12] = {true, false, true, false, true};
  int table[QUANTIZER_TABLE_SIZE];
  uint8_t count = buildQuantizerTable(notes, table);
  SlideQuantizer q;
  float output = q.process(196, table, count, 2, 1, 0, true, 0);
  for (int step = 1; step <= 18; ++step)
    output = q.process(196 + step, table, count, 2, 1, step * interval, false, output);
  assert(q.sourceNote == 14 && q.target == 955.5f);
  assert(output == 819); // Departure from marked C, at the beginning of the glide.
  uint32_t duration = q.ramp.duration;
  uint32_t started = q.ramp.started;
  assert(close(q.ramp.value(started + duration / 2), 887.25f));
  assert(q.ramp.value(started + duration) == 955.5f);
  // Empty scale freezes the actual in-between voltage, rather than its target.
  output = q.process(214, nullptr, 0, 2, 1, started + duration / 2, false, 887.25f);
  assert(output == 887.25f && q.ramp.duration == 0);
  return duration;
}

int main() {
  assert(std::abs(int(rampDuration(10000)) - int(rampDuration(1000)) * 10) < 20);
  InputCVSpeed speed;
  for (uint32_t t = 0; t <= 16000; t += 2000)
    speed.observe(196 + float(t) * 0.000017f, t);
  assert(close(speed.perMicrosecond(196.272f, 16000), 0.000017f, 0.00000001f));
  for (uint32_t t = 18000; t <= 60000; t += 2000) speed.observe(196.272f, t);
  speed.observe(230.272f, 62000);
  assert(speed.perMicrosecond(230.272f, 62000) > 0.001f); // A step after a long hold is fast.

  CVSlideRamp ramp;
  ramp.snap(819);
  uint32_t wrapStart = 0xFFFFF000U;
  ramp.glideTo(955.5f, 0.000034f, wrapStart);
  assert(close(ramp.value(wrapStart + ramp.duration / 2), 887.25f));
  float interrupted = ramp.value(wrapStart + ramp.duration / 2);
  ramp.glideTo(1092, 0.000034f, wrapStart + ramp.duration / 2);
  assert(close(ramp.start, interrupted)); // Retarget without a discontinuity.
  ramp.snap(0); ramp.glideTo(4095, 0, 0);
  assert(ramp.duration == MAX_SLIDE_US);
  ramp.snap(0); ramp.glideTo(4095, 1000000, 0);
  assert(ramp.duration == MIN_SLIDE_US);

  bool chromatic[12];
  for (bool &note : chromatic) note = true;
  int table[QUANTIZER_TABLE_SIZE];
  uint8_t count = buildQuantizerTable(chromatic, table);
  // Every source pitch class, both directions, every octave shift and output clipping.
  for (int octave = 0; octave <= 4; ++octave) {
    for (int source = 1; source < 62; ++source) {
      for (int direction : {-1, 1}) {
        SlideQuantizer q;
        float input = 17 * source - 8;
        float output = q.process(input, table, count, octave, 1U << (source % 12), 0, true, 0);
        float initial = output;
        for (int step = 1; step <= 10; ++step)
          output = q.process(input + direction * step, table, count, octave,
                            1U << (source % 12), step * 2000, false, output);
        assert(q.sourceNote == source + direction);
        assert(output >= 0 && output <= 4095);
        if (q.target != initial) assert(q.ramp.duration > 0);
        output = q.process(input + direction * 10, table, count, octave, 0,
                           20000 + q.ramp.duration, false, output);
        assert(output == q.target);
      }
    }
  }
  // A marked destination does not cause a slide from an unmarked source.
  SlideQuantizer q;
  float output = q.process(196, table, count, 2, 1U << 1, 0, true, 0);
  output = q.process(206, table, count, 2, 1U << 1, 10000, false, output);
  assert(output == 13 * 68.25f && q.ramp.duration == 0);
  // The new C# source is marked: its outgoing transition must glide.
  output = q.process(223, table, count, 2, 1U << 1, 20000, false, output);
  assert(q.target == 14 * 68.25f && q.ramp.duration > 0);
  output = q.process(223, table, count, 2, 1U << 1, 21000, true, output);
  assert(output == q.target && q.ramp.duration == 0); // Preset/edit force snaps.

  // Jitter around the same boundary cannot continually alternate note targets.
  q = SlideQuantizer();
  output = q.process(196, table, count, 2, 0, 0, true, 0);
  for (int step = 1; step <= 100; ++step) {
    output = q.process(204.5f + (step % 2 ? 0.5f : -0.5f), table, count, 2,
                       0, step * 2000, false, output);
    assert(q.sourceNote == 12);
  }
  std::puts("PASS: input-speed timing, slow/fast ramps, outgoing-note selection, all roots/octaves/directions, clipping, timer wrap, empty-scale freeze, interruption, recall and jitter.");
}
