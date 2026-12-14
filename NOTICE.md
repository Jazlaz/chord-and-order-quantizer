# Attribution and licensing status

## HAGIWO

The firmware and underlying FREX FUNC CV circuit derive from HAGIWO's Dual Quantizer. The original article publishes the source and requests a link when building a new product from it. Retain that credit in redistributions and derivatives. [Original article and code](https://note.com/solder_state/n/nb8b9a2f212a2) · [Demonstration](https://youtu.be/6FJpljEYZq4)

The paired scale/octave bank, preset-input behavior, firmware tests, 12 HP carrier and matching front-panel implementation are additions in this project.

## KiCad and Seeed

Standard KiCad symbols, footprints and models are used in the electronic designs and assembly render. KiCad library material is distributed under CC BY-SA 4.0 with the KiCad design exception. Its official license page explains the exception and redistribution terms. [KiCad library license](https://www.kicad.org/libraries/license/)

The XIAO socket footprint follows the official Seeed XIAO footprint's through-hole pad positions, with enlarged socket drills. [Seeed XIAO documentation and footprint resources](https://wiki.seeedstudio.com/Seeeduino-XIAO/)

## Firmware dependencies

Arduino/Seeed SAMD core, FlashStorage, Encoder, Adafruit GFX, Adafruit SSD1306 and Adafruit BusIO are external dependencies. Install them from their maintained distributions and retain their own license notices when redistributing them.

The host display stub includes the unmodified classic `glcdfont.c` from Adafruit GFX 1.12.6 for pixel-layout tests. Its BSD notice is included as `tests/firmware_stubs/Adafruit_GFX_LICENSE.txt`.

## Project license

A project-wide license for the repository's original additions has not yet been selected. Upstream material retains its applicable terms. Publishing the source does not assign a new license to third-party material.
