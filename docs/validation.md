# Validation record

Release **v0.2.0** checked on **2026-12-30**, using main-board revision 12 and front-panel revision 3.2. The original hardware CAD and fabrication checks were recorded with the initial publication on 2026-12-14.

## Firmware

The published sketch compiles from a clean public checkout using Arduino CLI 1.5.1 and `Seeeduino:samd:seeed_XIAO_m0` with Seeeduino SAMD 1.8.6. Reported program storage is **67,796 bytes of 262,144 bytes**. Library versions are listed in `firmware/README.md`. The release test checkout excludes the per-board `local_cv_measurements.h` and uses the default output mapping.

All **nine** host-test programs pass with GCC 15.2.0 in C++11 mode.

| Test | Coverage |
| --- | --- |
| Quantizer logic | 10,723,328 pitch checks across all 4,096 scale masks, table bounds, ties, stale entries, empty scales and octave clipping |
| Preset logic | Scale masks, all 25 octave pairs, slide masks, version-1/version-2 migration, checksum corruption, sequencing and debounce |
| Simulated sketch | STORE/CLEAR holds, octave recall at fixed CV, dirty flags, preset edge queues, flash-write counts, restart and OLED text bounds |
| Envelope firmware | Correct D1/D2 PWM routing, all 676 attack/decay pairs, independent note triggers, ENV OFF and idle behavior |
| Harmony labels | Recognized chord/scale fixtures, all 4,096 masks, transpositions, channel symmetry and bounded text |
| Slide logic | Input-speed timing, slow/fast ramps, outgoing-note selection, clipping, timer wrap, interruptions, recall and jitter |
| Slide firmware | All 24 note controls, held-edit cancellation, persistence, independent glides, envelope triggering and OLED markers |
| Clock-mode firmware | PRESET/SAMPLE selection, both-channel capture/hold, slide completion, pulse timing, mode persistence, startup and OLED bounds |
| Output calibration | Fractional glides, code bounds, fallback mapping and both DAC writes |

Run the same tests with `python tools/test_firmware.py`. The vendored font fixture makes the host display test independent of an installed Arduino library directory.

## KiCad

Both published production projects pass native KiCad 10.0.6 DRC with **zero layout violations, zero unconnected items and zero schematic-parity issues**. Both schematics pass ERC with zero violations.

The 23 inter-board mating pins and four main-board support centers were checked against the board transform. The revision-3.2 OLED support-slot centers are 21.5 mm apart horizontally and 23.5 mm vertically. Nine module pin slots use 1.1 × 2.2 mm plated drills. The seven jack mounting holes use grounded plated rings. All four native production files retain project-relative custom library references.

The published main-board BOM uses the final PCB values. The separately listed off-board `R_PRESET` is the 100 kΩ pull-down required by the supplied preset firmware.

## Manufacturing

The released Gerber and drill sets correspond to the production boards. The front-panel revision-3.2 processed CAM data was previously compared against the submitted artwork, including the updated OLED slots, copper, silkscreen, hole locations and exposed jack-ground rings.

## Physical checks

The builder has assembled and operated the module. The [front photograph](images/built-module.png) shows it powered in a Eurorack case. An ENV1 commissioning fault was traced to a cut connection from XIAO D1 to R14 and repaired. This finding is documented in the build guide.

The CAD renders use simplified module and mechanical envelopes. Match your purchased OLED and encoder pin rows and support holes to the actual-size PDF, verify the long-header insertion at the 25 mm gap and inspect jack-wire clearance during assembly.

The functional build report complements the software and CAD checks. Quantitative characterization of pitch accuracy, noise, current draw, slide timing and long-term reliability is outside this release's validation record. Carry out the calibration and first-power tests on your own build.

## Release checks

The front photograph retains the original image pixels while its XMP and other nonessential metadata are stripped. The public file set is checked for personal paths and credentials. Local per-board calibration data remains excluded by `.gitignore`. Manufacturing archives are checked against their unpacked contents and recorded SHA-256 hashes.
