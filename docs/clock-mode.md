# Clock mode

Scroll past **SENS CH2** to **CLOCK MODE** on the settings page. Click the encoder
to switch between the two choices:

| Mode | CLOCK IN action | Pitch between pulses |
| --- | --- | --- |
| PRESET | Advance to the next occupied paired preset | Continuously quantizes both inputs |
| SAMPLE | Capture both pitch inputs using the current preset | Holds the captured targets |

The mode is global. Loading a preset leaves it unchanged. No rewiring is needed.
The settings and preset-page footers show `D7=NEXT` or `D7=SAMPLE`.

## SAMPLE operation

- Both channels capture on the same accepted rising edge and use their own scales,
  octaves, sensitivity and slide marks. The active preset stays selected.
- Moving either input between pulses does not select a new pitch target.
- A marked departure still makes a timed slide. It finishes between clocks,
  using the continuously observed live input speed, even when the input stops.
- ENV NOTE triggers only when the captured target changes. Capturing the same
  note again does not retrigger the envelope.
- Note, octave, sensitivity and manually recalled preset changes take effect on
  the next clock. Returning to PRESET resumes continuous quantization immediately.
- On power-up in SAMPLE, both outputs start at 0 V and wait for the first pulse.
  An input already HIGH at boot is not treated as a new pulse.

The existing input qualification applies in both modes: the clock must remain
LOW for at least 20 ms before another rising edge is accepted. A held HIGH does
not repeat. The main loop reads the CV inputs after accepting the edge; OLED
transfers can add latency. If multiple SAMPLE edges arrive before the main loop
can read CV, they produce one fresh capture rather than replaying unavailable
old CV values. This is intended for performance clocks, not audio-rate sampling.
PRESET edges retain their existing ordered advance queue.

## Remember the mode

Changing CLOCK MODE takes effect immediately without writing flash. An unsaved
change adds `*` to the preset badge. Hold **STORE** for 0.8 seconds to save the
selected preset and current global clock mode together. CLEAR also saves the
global mode when it clears a slot. LOAD does not discard an unsaved clock mode.

The mode lives in a separate validated record after the version-3 preset bank;
existing preset formats and the legacy settings area are unchanged. Missing or
invalid mode records default to PRESET. Only explicit STORE/CLEAR commits flash.
