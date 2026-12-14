# Front-panel assembly — revision 3.2, direct solder

## Board stack

OLED and complete Fermion encoder modules sit on the visible front on 3 mm
insulating spacers. Their straight header pins pass down through the front PCB
for direct soldering on its back. Jack bodies and panel sockets are behind the
front PCB. Four M3 spacers hold the original main board 25 mm away, with its
components facing into the rack. The printed main PCB is unchanged.

Allow a 15 mm rear envelope for jack bodies, terminals and short jack wires.
Trim main-board solder tails in the gap to at most 3 mm, leaving about 7 mm
clearance within the 25 mm surface-to-surface separation.

## Mating hardware for the 25 mm gap

The footprint uses Samtec SSW single-row sockets, **8.51 mm high and 2.41 mm wide**, on the panel back. Suggested configured mates on the carrier back are Samtec MTSW with a **0.770 inch / 19.558 mm post**, 2.54 mm body height and 26.16 mm overall pin length. The expected socket insertion is:

```
8.51 + 2.54 + 19.558 - 25.00 = 5.608 mm
```

This is within SSW's specified 3.68-6.35 mm insertion range and allows room for dimensional tolerances. The corresponding solder tail is approximately 4.06 mm; it passes through the existing 1.6 mm carrier.

| Quantity | Panel socket | Carrier configured male header |
|---|---|---|
| 7 | SSW-102-01-L-S | MTSW-102-12-L-S-770 |
| 1 | SSW-104-01-L-S | MTSW-104-12-L-S-770 |
| 1 | SSW-105-01-L-S | MTSW-105-12-L-S-770 |

The MTSW numbers are dimensional configurations derived from the manufacturer's ordering system; stock and any minimum order quantity have not been established. Confirm these configurations with the supplier. Equivalent 2.54 mm sockets/long-post headers can be used if their body widths, solder tails and **combined mating height at 25 mm** match this stack. A generic short male/female header pair will not span this gap.

## Direct-pin orientation

**View the modules from their display/knob face**, not from their backs.

| Module | Horizontal row | Left-to-right order |
|---|---|---|
| OLED | At TOP of display | 1 GND, 2 VCC/3V3, 3 SCL, 4 SDA |
| Encoder | At BOTTOM, below knob | 1 VCC/3V3, 2 GND, 3 A, 4 B, 5 C/switch |

Both rows have 2.54 mm pitch. Use straight 1x4 and 1x5 pin strips. Fit the long
posts downward toward the panel, checking that the chosen pins span the 3 mm
module gap plus 1.6 mm front PCB and leave enough length for soldering. Set the
gap with the insulating spacers before soldering. Trim protruding rear ends
after soldering to preserve clearance to the main board. Replace a factory
right-angle OLED header with a suitable straight strip if necessary.

The module's plated holes, pin strip and panel plated holes form one direct
connection. **No flying wires are used for OLED or encoder.** Only the seven
panel jacks retain short wires.

The first pad in each row is rectangular. Viewed from the back the order looks
reversed; follow the signal names and pad numbers. Encoder C is the powered
module's switch signal, not the common of a bare encoder.

## Header and support geometry

All coordinates below are from the upper-left panel corner, viewed from front.

| Feature | Coordinates / size |
|---|---|
| OLED header pins 1-4 | x26.49, 29.03, 31.57, 34.11 mm; y11.50 mm |
| Encoder header pins 1-5 | x25.22, 27.76, 30.30, 32.84, 35.38 mm; y125.20 mm |
| Plated header hole | 1.1 x 2.2 mm vertical slot; 2.1 x 2.8 mm copper land |
| OLED support slot centers | x19.55/41.05 mm; y12.00/35.50 mm |
| Encoder support slot centers | (17.60,114.00), (43.00,114.00) mm |
| Support slots | 5.2 x 3.2 mm horizontal NPTH |

The encoder's 25.4 mm mounting spacing and roughly 11.2 mm pin-row offset
follow the user's ruler photograph and the manufacturer's pin pitch. The
photo is not a precision mechanical drawing. Verify the actual module on the
template before soldering or ordering.

The OLED mounting pattern is nominally 21.5 mm wide by 23.5 mm high, with its top mounting
line 0.5 mm below the pin row. That offset is photo-based and **not measured
on the purchased OLED**. Its exact header-to-mount fit must be checked on
the true-size template before ordering. Do not assume the supplier's overall
board dimensions establish these hole positions.

Use four 3 mm insulating OLED supports with M2 bolts/nuts, and two 3 mm
insulating encoder supports with M3 bolts/nuts. Wide insulating washers
(at least 6 mm outside diameter) bridge the support slots. Select bolt lengths
for the actual module thickness, supports, panel, washers and nut engagement.
Keep factory solder joints clear of the panel; pins alone should pass through
the matching pin row. Do not force misaligned pins or supports.

For M2 supports, the slots give approximately +/-1.6 mm horizontal and
+/-0.6 mm vertical adjustment. For M3 supports, adjustment is about +/-1.1 mm
horizontal and +/-0.1 mm vertical. These are theoretical limits; leave
practical fitting tolerance. The plated pin slots allow modest additional
vertical pin clearance while preserving the fixed 2.54 mm horizontal pitch.

The reserved encoder board envelope is 33.8 x 27.43 mm, ending 0.785 mm above
the panel bottom. Check the actual edge and knob against the template. The
OLED envelope is 29.28 x 27.1 mm. Actual shape and header offset may vary.

## Electrical paths

OLED U1 pins 1-4 connect directly to panel J8 pins 1-4, which mate to original
main-board U2 pins 1-4. Encoder SW1 pins 1-5 connect directly to panel J9 pins
1-5, which mate to original main-board SW1 pins 1-5. Both use 3.3V.

There are no added encoder pull-ups, OLED reset network, or display strap
changes. Retain the powered Fermion module's existing components and the
main board's conditional I2C pull-up policy. Encoder GND and the OLED/encoder
mating grounds have narrow manual copper spokes and vias for solderability.
A narrow ground return joins the two mating grounds along the left edge.

## Jack wires

Use metal jack washers no larger than **10 mm outside diameter**. The tip pad
starts 5.8 mm from the mounting-hole center; a 12 mm metal washer can overlap
it and short the tip to the grounded ring. This restriction concerns jack
washers, not the separate M2/M3 module-support washers.

Place the wide insulating module-support washers at the front-panel slots.
Use appropriate smaller heads at the OLED module so no washer presses its glass.

Fit Thonkiconn WQP518MA bodies from the back and secure their nuts on the front.
The tip wire pad marked T is 7 mm above each jack; sleeve ground G is 7 mm below.
The 6.3 mm plated mounting holes have exposed 9.2 mm GND rings on both faces.
Wire every sleeve even though the nut/washer may also touch its grounded ring.
Use continuity to identify tip/sleeve; leave the normally closed terminal unused.

| Wire pads | Front label | Main-board mate |
|---|---|---|
| W1 | CV1 IN | J2 |
| W2 | CLOCK IN | J3 |
| W3 | CV2 IN | J1 |
| W4 | CV1 OUT | J4 |
| W5 | ENV1 OUT | J6 |
| W6 | CV2 OUT | J5 |
| W7 | ENV2 OUT | J7 |

Each T pad connects to the mate's pin 1 (original jack T). Each G pad connects
to pin 2 (original jack S/GND). Jack center rows are y46.5, y69 and y91.5 mm.

## Assembly order

1. Print `drill_template.svg` at 100%, confirm its 10 mm ruler, then place the
   actual modules over both pin and support rows. Resolve any mismatch before ordering.
2. Fit the back-side panel sockets, using `mating_map.json` for the original-board mates.
3. Fit straight pin strips through the modules and front PCB with insulating
   spacers setting the 3 mm gap. Verify signal order from the module FRONT.
4. Secure supports, then solder the direct pin rows and trim rear tails.
5. Fit and wire the jacks. Insulate their wires and keep them within the rear envelope.
6. With power removed, fit main-board back-side long-post mates and the 25 mm
   spacers. Bring the boards together evenly; screws/spacers carry the load.
7. Check all ground, 3.3V, OLED, encoder and jack paths by continuity before power.
8. Follow the original board's JP1 rack/USB isolation instructions. Check display
   and encoder operation on powered hardware; CAD checks do not establish operation.
