# Changelog

## 0.2.0 — 2026-12-30

### Firmware

- Reverse rotary-encoder direction for navigation and parameter changes.
- Add chord-pattern labels for the enabled notes on each channel and a combined scale suggestion on the OLED.
- Add per-note outgoing slide marks and independent timed glides derived from recent input CV speed. A 0.8-second note hold toggles slide.
- Store both slide masks with each paired preset. Preset format 3 retains read compatibility with formats 1 and 2, which load with slide off.
- Add global PRESET and SAMPLE clock modes. PRESET advances the shared bank. SAMPLE captures both pitch targets on each accepted gate and holds them between gates. Explicit STORE/CLEAR also saves the global mode.
- Add optional measurement-based output calibration through a per-board local header. Public builds use the original mapping until the builder supplies their measurements.
- Improve OLED note, chord, scale, envelope-control and preset feedback.

### Hardware build and documentation

- Document the assembled, working prototype with the builder's front photo.
- Record the repaired ENV1 cut trace as a commissioning example.
- State every signal input and output range, with an explicit instruction to keep all inputs between 0 V and +5 V.
- Expand slide, clock-mode and calibration instructions.
- Reference main-board revision 12 and front-panel revision 3.2 for fabrication.
- Add a versioned GitHub release containing the manufacturing archives and checksums.

### Verification

- Expand the host suite to nine test programs, including dedicated envelope, harmony-label, glide, sampled-clock and calibration coverage.
- Build the public firmware from a clean checkout without a per-board calibration header.
- Remove embedded metadata from the published build photo and check the release payload for private paths and credentials.

Flashing a new sketch can erase saved flash presets. Record important settings before uploading. The photograph and builder's functional report document a working prototype. Calibration and physical checks remain part of each build.

## Initial publication

The initial, untagged publication included the dual-channel quantizer, 16 paired scale/octave presets, the 12 HP main board, revision-3.2 PCB front panel, BOMs, Gerbers, assembly views and build instructions.
