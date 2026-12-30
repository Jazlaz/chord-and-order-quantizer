# Per-note slide

Each quantizer has an independent slide mark for each enabled pitch class.

- A short encoder click toggles the selected note on release.
- Hold for **0.8 seconds** to toggle slide without disabling the note.
- A marked note shows a black `~` inside its white circle.
- Holding an off note enables it with slide. Holding again removes slide only.
- Turning a note off also clears its slide mark.
- Scrolling away or recalling a preset cancels a held note edit.

The mark belongs to the **departure note**. For example, marking C makes a
transition from C to D slide; it does not make an unmarked B slide into C.
The mark applies in every octave, in both ascending and descending motion.

## Glide timing

The glide starts when the input selects the next quantized note. Its duration is
the output interval divided by the recent input CV speed, using the existing
input/output calibration. Faster input movement produces shorter slides;
slower movement produces longer slides. The output follows a linear timed ramp
and completes it even if the input stops moving after selecting that note.

Input speed is estimated from recent net movement, using up to eight samples
spaced at least 2 ms apart. This avoids treating every ADC noise step as motion.
Duration is limited to **2 ms–10 seconds**; when speed cannot be estimated, the
upper limit is used. Small quantizer-boundary hysteresis rejects jitter, while
continuous evaluation detects slow input ramps.

If another marked departure occurs during a glide, the ramp retargets from its
current voltage. An unmarked departure snaps normally. In PRESET clock mode,
startup, preset recall and note/octave/sensitivity edits re-establish pitch
directly. In SAMPLE, only a clock selects a new target; a glide continues to its
captured target between clocks. Editing and recall wait for the next clock.
An empty scale freezes the current output when quantization next runs. Outputs
remain limited to the existing DAC range.

Envelopes trigger once when a new quantized target is selected, at the beginning
of its transition. The intermediate glide voltages do not retrigger envelopes.
The pitch readout continues to show the rounded commanded output pitch.

Slide marks are part of each [paired preset](presets.md), including dirty status,
STORE, LOAD, D7 advance and power-cycle recall. Only explicit STORE/CLEAR writes
flash. Older preset formats load with all slide marks off.

The host tests exercise all 24 note controls, both channels, upward/downward
movement, speed-dependent duration, interrupted ramps, output limits, timer
wraparound, envelope triggering, stored masks and old-format migration. Physical
CV timing and the small OLED marker still need checking on the assembled module.
