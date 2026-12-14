# Main board, revision 12

Open `Quantizer_Eurorack.kicad_pro` in KiCad 10. The folder includes the circuit, PCB, local `Quantizer` symbol library and `QuantizerBoard.pretty` footprints. Install KiCad's standard libraries for the other symbols, footprints and component models.

The carrier measures 56 × 105 mm and uses two copper layers on 1.6 mm FR-4. `BOM.csv` uses the final PCB's assembly values. Match component reference numbers using the schematic and the assembly drawings in `docs/images/`, because the board prints component values in the reference positions.

For the current preset firmware, fit the extra 100 kΩ pull-down in the BOM between R7 pad 2 / XIAO D7 and GND. Follow the [build guide](../../docs/build-guide.md) for power, module pinouts and assembly.

Gerbers and drill files are under `manufacturing/main-board/`. The matching panel is revision 3.2 under `hardware/front-panel/`.
