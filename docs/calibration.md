# Calibration and checkout

Both pitch paths target 1 V/octave after adjustment. Set **SENS1/SENS2 to their startup midpoint** and both octave settings to zero shift before calibration. Choose a chromatic mask so each semitone is available, or choose C-only for octave checks.

## Pitch-input calibration

The sketch contains one multiplicative input coefficient per channel, `AD_CH1_calb` and `AD_CH2_calb`. Their starting values are both 0.8. They compensate the input-divider and ADC scale together with the sensitivity setting.

1. Apply accurately measured positive CV to CV1 IN. Use points comfortably inside the range, such as 1 V, 2 V and 3 V.
2. Check the selected note on the OLED as the input rises by one volt. It should advance by one octave at the same SENS and OCT settings.
3. Adjust channel 1's coefficient in the sketch if the span is incorrect. A coefficient increase causes a given input voltage to select a higher note. Re-upload with JP1 open, then repeat the measurements.
4. Repeat for CV2 IN and `AD_CH2_calb`.

The display shows the commanded note rather than a measured output voltage. Its note convention labels 0 V as C0. Confirm electrical pitch accuracy at the output as a separate step.

## Output gain

RV1 adjusts the internal-DAC channel feeding **CV1 OUT**. RV2 adjusts the MCP4725 channel feeding **CV2 OUT**.

1. Keep input calibration and sensitivity fixed. Select a C-only scale and apply a stable midrange input.
2. Measure the output with a precision voltmeter or check the interval on a calibrated VCO.
3. Increase that channel's octave setting by one. Adjust its trimmer so the measured change is 1.000 V, or the VCO interval is one octave.
4. Repeat across multiple octaves and repeat for the other channel. Check both channels independently under your normal patch load.

The output stages provide gain adjustment. Record any residual offset and range limitation in your build notes. Outputs clip at the available positive rail, so perform interval checks away from the top and bottom limits.

## Functional test

Store two presets that differ only in channel 1's octave. With fixed CV inputs, send slow gates to CLOCK IN. Confirm that both preset badges advance, channel 1 shifts by one octave and channel 2 holds its previous commanded pitch. Repeat with only channel 2 changing.

Holding a gate HIGH must produce one advance. A LOW interval of at least 20 ms must re-arm it. Test STORE, ordinary power-cycle recall and CLEAR. Test that ENV NOTE produces an envelope when its channel's quantized pitch changes and that attack/decay controls affect the result.

For storage details and limits, see the [preset guide](presets.md).
