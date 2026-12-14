# Validation record

Checked on 2026-12-14 for main-board revision 12 and front-panel revision 3.2.

## Firmware

The published sketch compiles using Arduino CLI 1.5.1 and `Seeeduino:samd:seeed_XIAO_m0` with Seeeduino SAMD 1.8.6. Reported program storage is **65,492 bytes of 262,144 bytes**. Library versions are listed in `firmware/README.md`.

All three existing host tests pass with GCC 15.2.0 in C++11 mode.

| Test | Coverage |
| --- | --- |
| Quantizer logic | 10,723,328 pitch checks across all 4,096 scale masks, table bounds, ties, stale entries, empty scales and octave clipping |
| Preset logic | Scale masks and all 25 octave pairs, version-1 migration, checksum corruption, 1,048,560 next-slot cases, debounce and timer wrap |
| Simulated sketch | STORE/CLEAR holds, octave recall at fixed CV, dirty flags, preset edge queues, flash-write counts, restart and OLED text bounds |

Run the same tests with `python tools/test_firmware.py`. The vendored font fixture makes the host display test independent of an installed Arduino library directory.

## KiCad

Both published production projects pass native KiCad 10.0.6 DRC with **zero layout violations, zero unconnected items and zero schematic-parity issues**. Both schematics pass ERC with zero violations.

The 23 inter-board mating pins and four main-board support centers were checked against the board transform. The revision-3.2 OLED support-slot centers are 21.5 mm apart horizontally and 23.5 mm vertically. Nine module pin slots use 1.1 × 2.2 mm plated drills. The seven jack mounting holes use grounded plated rings. All four native production files retain project-relative custom library references.

The published main-board BOM uses the final PCB values. The separately listed off-board `R_PRESET` is the 100 kΩ pull-down required by the supplied preset firmware.

## Manufacturing

The released Gerber and drill sets correspond to the production boards. The front-panel revision-3.2 processed CAM data was previously compared against the submitted artwork, including the updated OLED slots, copper, silkscreen, hole locations and exposed jack-ground rings.

## Physical checks

The CAD renders use simplified module and mechanical envelopes. Match your purchased OLED and encoder pin rows and support holes to the actual-size PDF, verify the long-header insertion at the 25 mm gap and inspect jack-wire clearance during assembly.

Hardware measurements for pitch accuracy, noise, current draw and long-term reliability are not included in this repository. Carry out the calibration and first-power tests on your own build.
