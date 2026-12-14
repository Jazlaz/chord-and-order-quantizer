# PCB fabrication

Order the two boards from their respective ZIP files.

| Board | Archive | Finished outline | Construction |
| --- | --- | --- | --- |
| Main board, revision 12 | `main-board-rev12.zip` | 56 × 105 mm | 2 layers, 1.6 mm FR-4, 1 oz copper |
| Visible front panel, revision 3.2 | `front-panel-rev3_2.zip` | 60.6 × 128.5 mm | 2 layers, 1.6 mm FR-4, 1 oz copper |

Each archive contains F.Cu, B.Cu, both solder masks, both silkscreens, Edge.Cuts and separate plated/non-plated Excellon drill files. The corresponding unpacked files are alongside the ZIPs. `SHA256SUMS.txt` records the release files.

For the front panel, preserve all seven 6.3 mm plated jack holes and their exposed grounded mounting rings. Keep the nine OLED/encoder pin slots plated at 1.1 × 2.2 mm. The support/rail slots are 5.2 × 3.2 mm NPTH. OLED mounting-slot center spacing is 21.5 mm horizontally and 23.5 mm vertically.

Check the manufacturer's preview for the complete outline, all holes and slots, and legible silkscreen. Choose mask color and surface finish according to your preferred appearance and assembly process. The visible front panel uses the PCB's silkscreen for its labels.

Confirm actual control-module fit on the [1:1 template](../docs/print/Eurorack12HP_Front_panel_rev3_2_1to1_A4.pdf) before ordering. The [build guide](../docs/build-guide.md) covers module variants and assembly tolerances.

Generate manufacturing data from the two production projects under `hardware/main-board/` and `hardware/front-panel/`. The assembled and exploded projects under `hardware/assembly-3d/` are viewing scenes.
