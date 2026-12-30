# Chord & Order

**A dual-channel Eurorack CV quantizer with 16 paired scale-and-octave presets.**

**Version 0.2.0 · Built and working hardware** · [Download the release](https://github.com/Jazlaz/chord-and-order-quantizer/releases/tag/v0.2.0) · [What changed](CHANGELOG.md)

<p align="center">
  <img src="docs/images/built-module.png" width="480" alt="Photograph of the built Chord and Order module installed in a Eurorack case, powered on with the OLED showing note keyboards, chord labels and a scale name">
</p>

<p align="center"><em>The assembled module, powered on in its rack. Photo supplied by the builder.</em></p>

<p align="center"><em>12 HP · XIAO SAMD21 · Two pitch channels · One shared preset sequence</em></p>

Feed two CV sources into the module, choose the notes each channel can play, and store their scales and octave shifts together. In **CLOCK MODE: PRESET**, each pulse at **CLOCK IN** advances both channels to the next saved preset. Choose **SAMPLE** to capture both pitch inputs on each pulse and hold the selected pitches between pulses. Build coordinated harmonic changes while your sequencers, envelopes, or other CV sources keep moving.

The OLED shows both note keyboards, the active preset, recognized chord labels and a scale suggestion. A single push encoder handles note selection, octave shifts, envelope settings, and preset storage.

## Features

- Two independently editable 12-note scales and octave shifts from −2 to +2.
- **16 preset slots**, each storing both channels' scales, octaves and slide marks.
- Per-note timed slides, with speed taken from the incoming CV movement.
- Gate-driven preset advance, with empty slots skipped and automatic wraparound.
- Selectable **CLOCK MODE: PRESET / SAMPLE**, using the same clock input.
- Chord labels for recognized enabled-note patterns and a scale suggestion from the two channels' note masks.
- Reversed rotary-encoder direction, applied to navigation and parameter editing.
- Two pitch outputs, using the XIAO's internal DAC and an MCP4725 DAC.
- Optional software output calibration from measurements of your own board.
- Two additional PWM-filtered attack/decay envelope outputs.
- Flash-backed preset storage with explicit hold-to-store and hold-to-clear controls.
- A mostly through-hole, two-layer main PCB and a separate PCB front panel.
- RXEF050 resettable fuse and IRF7416 reverse-polarity protection on the rack +5 V input.

## Build it

1. Read the [build guide](docs/build-guide.md), including the **100 kΩ preset-input pull-down** and rack/USB jumper instructions.
2. Order the [main-board](manufacturing/main-board-rev12.zip) and [front-panel](manufacturing/front-panel-rev3_2.zip) Gerber sets. Print the [actual-size fit template](docs/print/Eurorack12HP_Front_panel_rev3_2_1to1_A4.pdf) before ordering the panel.
3. Source the [main-board BOM](hardware/main-board/BOM.csv) and [panel hardware](hardware/front-panel/hardware_BOM.csv).
4. Follow the [front-panel assembly guide](hardware/front-panel/ASSEMBLY.md) for the controls, jack wires, long headers, and 25 mm board spacing.
5. [Compile and upload the firmware](firmware/README.md), then [calibrate the two channels](docs/calibration.md).
6. Follow the [preset guide](docs/presets.md) to create and clock your progression.

## Connections and voltage ranges

> **Please do not apply negative voltages or voltages higher than +5 V to any input. Keep CV1 IN, CV2 IN and CLOCK IN within 0–5 V.** Condition bipolar LFOs and larger gate signals before connecting them.

| Panel marking | Nominal voltage range | Function with the supplied firmware |
| --- | --- | --- |
| CV1 IN / CV2 IN | **0–5 V input** | Pitch CV for each quantizer |
| CLOCK IN | **0–5 V gate input** | Advance presets or capture both pitch inputs, selected by CLOCK MODE |
| CV1 OUT | **Approximately 0–5 V output** | Channel 1 pitch, XIAO internal DAC, calibrated for 1 V/octave |
| CV2 OUT | **Approximately 0–5 V output** | Channel 2 pitch, MCP4725, calibrated for 1 V/octave |
| ENV1 OUT / ENV2 OUT | **Approximately 0–5 V output** | Attack/decay envelopes triggered by that channel's quantized target changes |

The module uses positive, unipolar CV. Pitch and octave shifts clip at the available output limits. The analog stages can fall slightly short of exactly 5 V, and pitch accuracy depends on calibration and load. Set both channels' scales and octaves for each harmonic step. Presets select allowed notes and octave shifts, while incoming CV determines the quantized pitch within those settings.

The rack must provide **regulated +5 V through a full 16-pin Eurorack power cable**. Open **JP1 before connecting USB**. The build guide describes the input conditioning and power arrangement.

## Hardware at a glance

| Part | Specification |
| --- | --- |
| Controller | Original Seeed Studio XIAO / Seeeduino XIAO **SAMD21** |
| Display | HR0088-style 0.96-inch 128×64 I²C OLED, 4-pin GND/VCC/SCL/SDA, address 0x3C |
| Encoder | DFRobot Fermion EC11 **SEN0235** powered module, with push switch |
| External DAC | MCP4725 breakout, address 0x60, specified six-pin header |
| Analog output stage | MCP6002, DIP-8 |
| Jacks | Seven Thonkiconn WQP518MA / compatible PJ398SM |
| Main board | Revision 12, 56 × 105 mm, two layers, 1.6 mm FR-4 |
| Visible front PCB | Revision 3.2, 60.6 × 128.5 mm, two layers, 1.6 mm FR-4 |
| Board separation | 25 mm between facing PCB surfaces |

The main-board component face points into the rack. OLED and encoder modules mount on the visible front. Jack bodies sit behind the panel and connect through short tip and sleeve wires.

## Explore the design

The photo above shows the physical build. The following views show the CAD assembly and its construction details.

| Folder | Contents |
| --- | --- |
| [`firmware/`](firmware) | Arduino sketch, quantizer logic, preset storage and dependency versions |
| [`hardware/main-board/`](hardware/main-board) | Editable KiCad circuit, carrier PCB, custom libraries and BOM |
| [`hardware/front-panel/`](hardware/front-panel) | Editable front panel, direct-solder module footprints and assembly guide |
| [`hardware/assembly-3d/`](hardware/assembly-3d) | Assembled and exploded KiCad viewing projects with local models |
| [`manufacturing/`](manufacturing) | Gerbers, plated/non-plated drill files and order ZIPs |
| [`docs/`](docs) | Build, calibration, preset instructions, printable template and renders |
| [`tests/`](tests) | Existing C++ quantizer, preset-format and simulated-firmware tests |

Browse the [main circuit PDF](docs/main-schematic.pdf) and [front-panel wiring PDF](docs/front-panel-schematic.pdf) directly in GitHub before opening KiCad.

Open the production projects in **KiCad 10** with the standard symbol, footprint, and 3D libraries installed. Local custom libraries use project-relative paths. For the full stack, open `hardware/assembly-3d/Eurorack12HP_Assembly.kicad_pcb` and press **Alt+3**.

<p align="center">
  <img src="docs/images/exploded.png" width="440" alt="Exploded KiCad view showing the front panel, spacers, headers and populated main board">
  <img src="docs/images/assembled-rear.png" width="440" alt="Rear KiCad view of the through-hole main board">
</p>

## Validation and build status

The builder has assembled and operated the module. During commissioning, ENV1 stayed high because of a cut trace between XIAO D1 and R14. Repairing that connection restored operation. The build photo documents the powered prototype.

The production files have been checked for connectivity, clearances, inter-board pin alignment, and the revision-3.2 OLED screw spacing. Release verification includes a clean SAMD21 compile and nine host-test programs covering the quantizer, presets, envelopes, harmony labels, slides, clock modes and output calibration. Details and the limits of these checks are recorded in [validation](docs/validation.md).

Confirm your actual OLED and encoder against the 1:1 template. The OLED screw centers are **21.5 mm horizontally × 23.5 mm vertically**. Module variants and header positions require a physical fit check. Calibrate and measure your assembled module before relying on its pitch accuracy.

## Credits

Chord & Order builds on **HAGIWO's Dual Quantizer** and its FREX FUNC CV circuit. This version adds paired scale/octave/slide presets, clock modes, harmony labels, calibration support, firmware checks, the 12 HP through-hole carrier, power protection, and the matching PCB front panel. Please retain the upstream attribution when sharing derivatives. [Original project and source code](https://note.com/solder_state/n/nb8b9a2f212a2) · [Original demonstration](https://youtu.be/6FJpljEYZq4)

See [NOTICE.md](NOTICE.md) for library credits and licensing status.
