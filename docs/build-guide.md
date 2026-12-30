# Building Chord & Order

This guide covers main-board revision 12 and front-panel revision 3.2 with the version-0.2.0 firmware. Use the BOM and native KiCad files together when sourcing parts.

## Signal voltage limits

**Please do not use negative voltages or voltages higher than +5 V as inputs.** CV1 IN, CV2 IN and CLOCK IN all require signals within **0–5 V**. Offset/attenuate bipolar CV and larger gates before connecting them.

CV1 OUT and CV2 OUT target approximately **0–5 V at 1 V/octave** after calibration. ENV1 OUT and ENV2 OUT provide approximately **0–5 V** envelopes. Outputs clip at the available positive range, and actual maximum voltage depends on the analog stage and load.

## Before ordering

Print `print/Eurorack12HP_Front_panel_rev3_2_1to1_A4.pdf` at **100% / Actual size** and disable Fit to page. Measure both sides of the 50 mm calibration square. Place the actual OLED and SEN0235 module over their pin rows and mounting slots at the same time.

The four OLED mounting-slot centers form a **21.5 × 23.5 mm** rectangle. Each slot is 5.2 × 3.2 mm. The encoder mounting centers are 25.4 mm apart. The OLED header offset is nominal and the encoder row offset was derived from a ruler photograph. Physical module measurements establish whether your particular boards fit.

Order one set of each production board. The main board is 56 × 105 mm and the panel is 60.6 × 128.5 mm. Both use two copper layers and 1.6 mm FR-4. The manufacturing folder contains the full Gerber and separate PTH/NPTH drill sets. Keep the nine module-pin slots plated and the seven large jack mounting holes plated. The ten support/rail slots are unplated.

## Parts and tools

Use the main-board BOM, front-panel BOM, and front-panel hardware BOM. Quantities for the long board-to-board headers replace the corresponding standalone harness connections on the main board. The display, encoder, and jacks appear across the interface BOMs because each has a connection on both boards. Purchase one display, one encoder module, and seven jacks for a complete module.

The build needs a soldering iron, flux, a multimeter, a known pitch-CV source, and a VCO or accurate voltage measurement for calibration. Q3 is the single SO-8 SMD MOSFET and has extended hand-soldering pads. Fit it before the taller parts.

### Part-specific assembly details

- XIAO uses two 1×7 female sockets. Fit the original SAMD21 model with USB toward the right edge in the main PCB's top view.
- MCP4725 has six pins in this design. From pad 1, use **GND, VCC/3V3, SDA, SCL, GNI/unconnected, OUT**. The board reserves 18 mm of body projection to the left of its header. Verify your breakout by signal labels.
- OLED uses **GND, VCC/3V3, SCL, SDA**. Its I²C address is 0x3C. The seven-pin Waveshare module has a different interface and mounting pattern.
- The SEN0235 powered encoder uses **VCC/3V3, GND, A, B, C/switch**. Supply it with 3.3 V. Identify the row from the module's front as described in the panel assembly guide.
- Verify the actual 2SC1815 pinout. The PCB expects **E, C, B** on pads 1, 2, 3.
- Fit C8 with its positive leg at +5 V, square pad 1. Use a 10 µF electrolytic rated at least 10 V.
- C7, C13 and C14 are 100 nF ceramic capacitors with 2.5 mm lead spacing. C15 is a local off-board 100 nF capacitor at the MCP4725's VCC/GND. A suitable capacitor already on the breakout can provide this function.
- C3/C4 footprints are for 1 µF film parts with 5 mm lead spacing.
- R1/R2 are conditional 3.3 kΩ I²C pull-ups. Check the breakout pull-ups before fitting them to avoid excessive parallel pull-up loading.

## Preset-advance input pull-down

The preset firmware uses XIAO D7 as a digital input with an **external 100 kΩ pull-down**. Add this resistor during assembly. It is an off-board addition to revision 12.

```text
CLOCK IN tip -- R7 33k --+-- XIAO D7
                        |
                       100k
                        |
                       GND
```

Connect the resistor between **R7 pad 2 / CLK_LOGIC / XIAO U1 pad 8** and GND. Retain the existing Schottky clamps. Insulate the resistor leads and check continuity before fitting the XIAO. The resistor is listed separately in the main-board BOM as `R_PRESET`.

Use conditioned **0–5 V gates** through CLOCK IN. Allow at least 20 ms LOW between rising edges. Holding HIGH produces one accepted edge, and HIGH during startup produces no action until released and reasserted. An accepted edge advances the preset in PRESET mode or captures both pitch inputs in SAMPLE mode. The [preset guide](presets.md) and [clock-mode guide](clock-mode.md) document the complete behavior.

## Rack power and USB

Use a full **16-to-16-pin Eurorack cable** and a rack that supplies regulated +5 V. On main J8, pins 11/12 provide +5 V and pins 3–8 provide GND. Align the cable's red stripe with the −12 V / pin-1 end marked on the PCB.

The rack supply path is J8 +5 V → RXEF050 → IRF7416 → JP1 → local +5 V. The XIAO supplies the 3.3 V rail. The fuse limits sustained fault current and the MOSFET provides reverse-polarity protection. This stage has no positive-overvoltage cutoff.

**Close JP1 for rack operation. Open JP1 before attaching USB for programming or USB power.**

Leave **JP2 OPEN** for protected operation. Bridging it bypasses both F1 and Q3. The IRF7416 uses pins 1–3 as source, pin 4 as gate, and pins 5–8 as drain. Follow the PCB orientation mark.

## Assemble the boards

1. Fit Q3, resistors, diodes, IC socket, capacitors, trimmers and low connectors on the main board. Follow diode stripes and electrolytic polarity. Use the assembly drawings to identify references because the PCB silkscreen prints values.
2. Add the off-board D7 pull-down. Check all supply rails for shorts.
3. Follow the [front-panel assembly guide](../hardware/front-panel/ASSEMBLY.md) for the direct-solder module rows and 3 mm insulating supports.
4. Mount the seven Thonkiconns through the front panel. Solder each tip to its **T** pad above the hole and each sleeve to **G** below it. Identify terminals with continuity mode and leave the switched-normal terminal unused.
5. Use metal jack washers of **10 mm maximum outside diameter**. A 12 mm washer can contact a nearby tip pad. Grounded mounting rings supplement the separate sleeve wires.
6. Fit the main-board long-post male mates on its bare back and the panel sockets on the panel's back. Use four 25 mm M3 spacers between the facing PCB surfaces. Trim tails and insulate wires in this gap.
7. Check every mate against `hardware/front-panel/mating_map.json`. Keep the main component face pointing into the rack. Bring the boards together evenly and let the spacers carry the mechanical load.

The front-panel guide gives the long-post Samtec configurations and insertion calculation. Purchase equivalents by verified mating height and body width. Confirm that your selected headers span the 25 mm gap and that screws engage properly.

## First power and checkout

1. Inspect solder bridges, power polarity, diode orientation and the Q3 pin-1 mark. Leave the XIAO and socketed IC out for the initial rail check where practical.
2. Check local +5 V with an appropriately current-limited source. Fit the controller and check 3.3 V.
3. Upload the firmware with JP1 open. Check that the OLED starts and both encoder rotation and push work.
4. Disconnect USB, restore the rack-power jumper arrangement, and test the module from the rack.
5. Calibrate both pitch paths, then test preset advance, note-change envelopes, STORE, restart and recall.

Continue with [calibration](calibration.md) and [preset operation](presets.md).

## ENV1 commissioning note

One assembled board had a cut trace between XIAO D1 and R14's lower pad. This left Q1's base at 0 V and ENV1 high. Repairing the trace restored operation. If you see the same symptom, disconnect power and check continuity from XIAO D1 / U1 pad 2 to R14 pad 1 before replacing components. A soldered wire bridge between healthy connection points can restore a damaged trace.
