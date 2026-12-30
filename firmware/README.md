# Firmware

Current release **v0.2.0**. See the [changelog](../CHANGELOG.md) for the changes from the initial published snapshot.

Open `HAGIWO_Dual_Quantizer/HAGIWO_Dual_Quantizer.ino` in Arduino IDE. Keep the accompanying headers in the same sketch folder. The optional `local_cv_measurements.h` holds the [output calibration](../docs/calibration.md) for a single physical board. The historical sketch filename preserves its HAGIWO provenance.

## Board and libraries

Use the original **XIAO SAMD21 / Seeeduino XIAO** and the **Seeed SAMD Boards** package. The board identifier is `Seeeduino:samd:seeed_XIAO_m0`.

Add this Boards Manager URL in Arduino IDE preferences, then install Seeed SAMD Boards and select Seeed Studio XIAO.

```text
https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
```

The checked dependency set is listed below. Wire and the SAMD PWM support come from the board package.

| Dependency | Version |
| --- | --- |
| Seeeduino SAMD board package | 1.8.6 |
| Adafruit SSD1306 | 2.5.17 |
| Adafruit GFX Library | 1.12.6 |
| Adafruit BusIO | 1.17.4 |
| Encoder by Paul Stoffregen | 1.4.4 |
| FlashStorage, providing FlashAsEEPROM.h | 1.0.0 |

Install the libraries through Arduino's Library Manager. Select the corresponding versions for a repeatable build. [Seeed's board setup instructions](https://wiki.seeedstudio.com/Seeeduino-XIAO/)

With Arduino CLI installed, the corresponding setup and compile commands are shown here. Run them from the repository root.

```sh
arduino-cli core update-index --additional-urls https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
arduino-cli core install Seeeduino:samd@1.8.6 --additional-urls https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
arduino-cli lib install "Adafruit SSD1306@2.5.17" "Adafruit GFX Library@1.12.6" "Adafruit BusIO@1.17.4" "Encoder@1.4.4" "FlashStorage@1.0.0"
arduino-cli compile --fqbn Seeeduino:samd:seeed_XIAO_m0 firmware/HAGIWO_Dual_Quantizer
```

## Upload

1. Fit the external **100 kΩ D7-to-GND pull-down** described in the build guide.
2. Open JP1, connect a USB data cable, choose the XIAO port and upload through Arduino IDE.
3. Disconnect USB before restoring JP1 for rack operation.
4. If the board needs bootloader recovery, follow Seeed's documented reset-pad procedure and select the new bootloader port.

FlashStorage's EEPROM emulation stores presets in internal flash. Uploading a new sketch can erase saved presets. Record important settings before reflashing and avoid removing power during STORE or CLEAR.

## Pin map

| XIAO pin | Connection |
| --- | --- |
| D0 / DAC | Pitch channel 1 |
| D1 | PWM envelope channel 1 |
| D2 | PWM envelope channel 2 |
| D3 / D6 | Encoder A / B |
| D4 / SDA | OLED and MCP4725 SDA |
| D5 / SCL | OLED and MCP4725 SCL |
| D7 | Conditioned CLOCK IN, selectable PRESET advance or SAMPLE capture |
| D8 / D9 | CV input 1 / 2 |
| D10 | Encoder push switch |

The OLED uses address **0x3C** and the MCP4725 uses **0x60**. The sketch writes to the DAC directly over Wire, so an extra MCP4725 library is unnecessary.

The main screen edits each channel's note mask. The settings page provides envelope enable, octaves, sensitivity and the shared preset bank. Hold STORE or CLEAR for at least 0.8 seconds. Read the [preset guide](../docs/presets.md) for complete timing, storage and migration behavior.

**CLOCK MODE** follows SENS CH2 on the settings page. Click to choose **PRESET** (continuous quantization with clock-driven preset advance) or **SAMPLE** (capture both inputs on a clock and hold their targets). STORE also saves this global mode for startup; preset recall leaves the mode unchanged. See the [clock-mode guide](../docs/clock-mode.md).

A short click toggles a note when the button is released. Hold a note for 0.8 seconds to toggle its outgoing slide, shown by a black `~` inside the white circle. A long press on a disabled note enables it with slide. The timed glide follows recent input CV speed; the two channels are independent. Slide marks are stored with presets. See the [slide guide](../docs/slide.md) for timing and performance details.

The encoder is configured as `Encoder myEnc(3, 6)` to reverse its direction relative to the initial firmware. The OLED also labels recognized chord patterns from each channel's enabled notes and suggests a scale from the combined note masks. These are pattern labels for the selected notes.

All three signal inputs require **0–5 V**. **Please do not apply negative voltages or voltages higher than +5 V.** The two pitch outputs and two envelope outputs have a nominal positive 0–5 V range, with calibration and analog headroom affecting the actual endpoints.

## Tests

The existing host tests compile against lightweight Arduino/display/EEPROM stubs and exercise the real sketch as well as the independent headers. Run them using Python 3 and a C++11-capable compiler.

```sh
python tools/test_firmware.py
```

Set `CXX` if your compiler has a different executable name or path. The test runner writes generated executables and display fixtures under ignored `tmp/quantizer-tests/`.
