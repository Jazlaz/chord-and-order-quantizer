# Assembly and exploded views

Open `Eurorack12HP_Assembly.kicad_pcb` in KiCad 10 and press **Alt+3** for the complete stack. Open `Eurorack12HP_Exploded.kicad_pcb` for the separated view. The exploded view adds 35 mm of visual separation to show the connections.

The viewing projects include the populated main-board STEP, control-module envelopes and hardware models using `${KIPRJMOD}/models/` paths. Keep the entire folder together. The schematic documents the 23 inter-board pins.

The physical design uses 25 mm between facing board surfaces, 3 mm front-module supports and main components facing into the rack. Header and spacer dimensions are documented in the [panel assembly guide](../front-panel/ASSEMBLY.md).

The XIAO, DAC breakout, jack wires and fasteners use simplified models. Check actual component clearances during assembly. Use the separate main-board and front-panel production projects for circuit edits and Gerber export.
