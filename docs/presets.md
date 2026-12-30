# 16 scale + octave + slide presets — D7 advance input

This guide applies to `../firmware/HAGIWO_Dual_Quantizer/HAGIWO_Dual_Quantizer.ino` with
all accompanying `.h` files in the same sketch folder. It supersedes
the original trigger-input behavior in the original schematic and wiring guide.
This repository ships the preset-capable sketch.

## What changes

- Each of the 16 slots stores the enabled notes, slide marks and octave settings of
  **both quantizers together**. The two octave settings are independent.
- In **CLOCK MODE: PRESET**, D7 (the former trigger/CLK input, IN1) advances to the next occupied slot.
  Empty slots are skipped; the last occupied slot wraps to the first.
- **CLOCK MODE: SAMPLE** instead captures both pitch inputs on each accepted pulse;
  it leaves the active preset unchanged. See the [clock-mode guide](clock-mode.md).
- IN2 → OUT2 and IN3 → OUT4 remain the two pitch paths. No pitch wiring changes.
- Preset recall restores both scales, slide marks and octaves. It does not change attack,
  decay, sensitivity, calibration, envelope mode, or the global clock mode.
  In SAMPLE, pitch changes from editing or recall take effect on the next pulse.
- D7 no longer directly triggers either envelope. `ENV NOTE` still triggers an
  envelope when that channel's quantized pitch changes, including a pitch change
  caused by preset recall. `ENV OFF` disables new note-triggered envelopes;
  an envelope already running finishes normally.
- The encoder still edits scales/octaves and operates the menu; your external
  gate advances presets without using the encoder. A button is optional, not required.

## Input wiring — add a 100 kΩ pull-down

Power off before changing connections. Retain the existing **33 kΩ series resistor
and Schottky clamps** on the original trigger input. Add an **external 100 kΩ
resistor from the D7 node to GND**, after the 33 kΩ resistor. The firmware uses
`INPUT`, not the internal pull-down.

```text
External gate ── IN1 jack tip ── 33 kΩ ──┬── D7
                                       │
                                     100 kΩ
                                       │
                                      GND
IN1 jack sleeve ─────────────────────── GND
```

Existing clamp connections at the D7 node:

- Lower diode: anode to GND, cathode/stripe to D7.
- Upper diode: anode to D7, cathode/stripe to 3V3.

The pull-down holds D7 LOW when the gate cable is unplugged or the source is not
driving it. The original firmware used an internal pull-down; this firmware uses
an external 100 kΩ instead. There is no additional wiring change for the octave
feature: retain the input arrangement that is already working.

Connect the gate source's ground through the jack sleeve. Never connect Eurorack
voltages directly to D7; this change is not an approval of arbitrary gate
amplitudes, negative voltages, or ±12 V signals.

Optional button only: connect XIAO 3V3 through a normally-open momentary button
to the jack-tip side of the 33 kΩ resistor. Disconnect that 3V3 feed when using an
external gate. Do not drive the input from both sources simultaneously. With
this button and the stated resistors, expect approximately 0 V released and
2.48 V pressed at D7. No button or 3V3 feed is needed for gate-only operation.

## Button/gate behavior in PRESET mode

- One accepted LOW → HIGH transition advances once. Holding HIGH does not repeat.
- The input must stay LOW for at least **20 ms** before another rising edge.
  This rejects short release bounces; it also means clocks with shorter LOW times
  will not advance on every pulse.
- HIGH at startup does not advance. Release it, wait at least 20 ms, then press.
- Accepted edges are queued during ordinary display updates and processed in order.
  This is a performance control, not an audio-rate input; flash writes may miss pulses.
- Advancing or loading a preset discards unsaved scale, slide and octave edits.
  Store first if wanted.

## Store and recall

1. Edit both scales and [slide marks](slide.md) on the keyboard page, then set **OCT1** and **OCT2**
   on the settings page. The existing -2 to +2 octave range is unchanged.
2. Scroll past the envelope/range settings to **SCALE PRESETS**.
3. Highlight **SLOT**, click the encoder, turn to choose **01–16**, then click
   again to leave slot selection. Choosing a slot alone does not load it.
4. Highlight **STORE (hold)** and hold the encoder button for at least **0.8 s**.
   This stores both current scales, slide marks and octave settings in the selected
   slot, replacing that slot's previous preset. It becomes the active slot.
   STORE also remembers the current global CLOCK MODE for power-up.
5. Make another pair of scales/octave settings, choose another slot, and STORE again.
6. Use your gate input to cycle through occupied slots.

**LOAD** recalls the selected occupied slot with one encoder click. Loading an
empty slot leaves the current scales alone. **CLEAR (hold)** removes the selected
slot after a 0.8 s hold; the final occupied slot cannot be cleared. If you clear
the active slot, the next occupied slot loads. A D7 advance during a STORE/CLEAR
hold or a held note edit cancels that hold.

The small `P01`–`P16` labels show the **active** slot beside each pitch label;
the two channels share the same slot number. `*` means a current scale, slide mask, octave or clock mode
differs from that slot or the initial bank has not yet been stored. The SLOT
menu is a separate **destination selection**, not an automatic recall.

## Persistence and limits

- Only explicit STORE/CLEAR actions write flash. Normal editing, LOAD, and D7
  advances do not wear flash by writing on every pulse.
- On startup, the lowest-numbered occupied saved slot loads. The last active
  slot is not remembered. With no valid preset bank, slot 01 is seeded in RAM
  from legacy scales if available, otherwise C-only on both channels. Press
  STORE to persist the bank.
- Envelope and sensitivity settings are not included in these presets and new
  changes to them are not saved. At restart they return to startup defaults, or
  to valid settings from the old firmware's legacy storage if present. Octaves
  now come from the loaded preset instead.
- Storage format 3 stores two slide masks per slot and occupies 135 bytes.
  Retained format-1 and format-2 banks (71 bytes) are readable with slide off.
  Format 1 inherits startup octaves; format 2 retains its per-slot octaves.
  The next STORE/CLEAR writes format 3; reading or advancing does not write flash.
- The global clock mode has a separate validated four-byte record following the
  preset bank. STORE/CLEAR saves it in the same flash commit. Older or invalid
  records default to PRESET; each slot continues to use the unchanged format 3.
- The legacy settings bytes are left untouched. The new bank has a format
  version and checksum; corrupt/invalid data is rejected rather than used.
- Stop preset pulses while storing and do not disconnect power during STORE or
  CLEAR. The flash write is not power-failure-proof and could lose the bank.
- The installed FlashStorage library documents that uploading a new sketch
  erases its stored data. Note down any existing presets before uploading and
  recreate them afterward. Format compatibility does not prevent upload erasure.
  Ordinary power cycles retain saved presets. This is not an external EEPROM.
- An intentionally empty scale is allowed; that channel holds its previous pitch.
  It does not mute audio or force the pitch output to zero.

## First test

1. Retain your working gate-input wiring; the octave feature needs no new parts.
2. Open the main sketch folder in Arduino IDE, select Seeeduino XIAO (SAMD21),
   then upload. Keep the local `.h` files alongside the `.ino`.
3. Set both channels to C-only and both octaves to zero shift. STORE in slot 01.
4. Keep the same scales but set OCT1 to +1 and OCT2 to zero. STORE in slot 02.
5. Apply a steady positive pitch CV away from the output limits, then send slow
   gates. The labels should alternate P01 ↔ P02; channel 1 should move one octave
   (nominally 1 V), while channel 2 stays unchanged. Holding HIGH must not repeat.
6. Verify the OCT1/OCT2 menu values follow the loaded preset. Try changing only
   OCT2 and confirm the `*` appears until STORE or LOAD.
7. Change attack/decay or sensitivity, then cycle: those settings must stay unchanged.
8. After storing has finished, power-cycle: slot 01 should load and both saved
   scale/octave pairs should still be available.

## Verification performed

The sketch was compiled for `Seeeduino:samd:seeed_XIAO_m0`. Host-side tests cover
all scale masks and octave pairs, quantizer bounds, preset serialization/checksum,
scale-only format migration, octave validation, occupied-slot
wraparound, edge debounce, held input, actual-sketch menu actions, fixed-CV
recall (including octave-only changes), unchanged envelope/sensitivity settings,
flash-write counts, simulated restart,
and OLED text bounds. These are software tests, not a physical breadboard test.
