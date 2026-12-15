# ESP32-C3 Desk Assistant Case

A compact, 3D-printable case for the cute ESP32 desk assistant. This version
drops the battery, BMS, boost converter, NRF24L01 and power switch. It holds
only:

- ESP32-C3 CORE, contracted version (21.0 x 51.0 mm, micro-USB)
- 0.96" SSD1306 128x64 I2C OLED
- MPU6050 (GY-521) motion sensor
- TTP223 touch module
- 2x 6x6 mm tactile switches
- 3-pin active buzzer module (8550 transistor type)

USB power only. The two buttons and the touch heart are on the top, the OLED
faces out of the front, and the USB socket exits through the right wall. The
51 mm board runs almost the full inside width, so it sits forward under the
button towers and the MPU6050 moves to the back of the base behind it.

![isometric](../manual/assets/case_iso.png)

## Files

| File | What it is | How to print |
| --- | --- | --- |
| `stl/cover.stl` | Main shell | **Upside-down**, top face on the bed |
| `stl/cover_print.stl` | Same shell, already flipped for printing | Top face on the bed |
| `stl/base.stl` | Bottom plate with snap-in ESP32-C3 CORE and MPU6050 cradles, vents, 4 countersunk M3 holes | Flat, countersinks up |
| `stl/plunger.stl` | Captive button cap for a 6x6 mm tactile switch | Flange down, 2x |
| `stl/buttons.stl` | Both plungers on one plate | Flange down, 1 job |
| `esp32_desk_case_c3.py` | Parametric CadQuery generator for all of the above (plus STEP) | — |

Rendered references (dimensioned layout plan, cross-sections, base-plate
views, button-stack close-up and the 360° turntable) are generated from the
same model and live in [`../case_360/`](../case_360/) at the repo root —
open `case_360/index.html` locally to browse them.

Regenerate the STL/STEP files (e.g. after changing a parameter) with:

```powershell
python -m pip install cadquery
python esp32_desk_case_c3.py
```

Output lands in an `out/` folder next to the script; copy the `.stl` files
you need from there into `stl/`.

## Printed dimensions

| Part | Size (mm) | Volume |
| --- | --- | --- |
| Cover | 57.2 x 51.2 x 42.0 | 22.0 cm³ |
| Base | 53.5 x 47.5 x 4.3 | 5.1 cm³ |
| Plunger | 8.4 x 8.4 x 7.2 | 0.28 cm³ |

Inside envelope: 54 x 48 x 42 mm. Walls and top are 1.6 mm, base plate 2.5 mm.
The board pocket is 51 x 21 mm (0.5 mm deep); the MPU pocket is at the back,
behind it.

## Print settings

- PLA or PETG, 0.4 mm nozzle, 0.2 mm layers
- 3 perimeters, 4 top/bottom layers, 15–20% gyroid infill
- Cover: `cover_print.stl`, top face on the bed, **no supports**
- Base: flat, countersinks facing up
- Plungers: flange on the bed, no supports
- If your printer bridges poorly, add a small support only under the OLED
  window. Everything else is designed to print clean.

## Hardware

- 4x M3 x 12 mm countersunk (flat-head) self-tapping screws
- 2x 6x6x5 mm tactile switches (6x6x7 also works; see below). Body width
  6.0-6.2 mm for the press-fit socket
- Thin double-sided tape or VHB for the TTP223 only
- Optional: a small foam pad behind the OLED to stop it rattling

The screw pilots are 2.5 mm diameter and 12 mm deep, so M3 x 12 is the right
length. Longer screws will bottom out.

## Wiring (ESP32-C3 CORE)

| Signal | C3 pin | Notes |
| --- | --- | --- |
| OLED SDA / MPU SDA | GPIO4 | shared I2C |
| OLED SCL / MPU SCL | GPIO5 | shared I2C, 400 kHz |
| OLED VCC / MPU VCC | 3V3 | |
| OLED GND / MPU GND | GND | |
| Touch OUT (TTP223) | GPIO10 | module output, HIGH while touched |
| Button B1 (forward, right) | GPIO21 | to GND, internal pull-up |
| Button B2 (back, left) | GPIO20 | to GND, internal pull-up |
| Buzzer I/O | GPIO3 | active LOW module, VCC to 3V3 |

The sketch avoids the C3 strapping pins (GPIO2/8/9) and the USB pins
(GPIO18/19). The C3 has no built-in touch peripheral, so the TTP223 digital
module is required; the firmware is already set to `TOUCH_IS_CAPACITIVE_PAD 0`.

The CORE board's two 16-pin headers are **not needed** for this case. Solder
short pigtails directly to the castellated pads, or fit the headers on the
component side only. Pins soldered under the board would hold it off the
pocket floor; the snap hooks grip the antenna-end short edge, clear of the
long-edge pin rows. The board sits with its micro-USB end against the right
wall and the antenna at the left.

**Set USB CDC On Boot = Enabled** (`CDCOnBoot=cdc`). GPIO20/21 are the C3's
hardware UART pins; with USB CDC enabled, `Serial` goes over the USB port and
those pins stay free for the buttons. If you disable CDC, the serial console
takes GPIO20/21 and the buttons stop working.

Valid Arduino IDE settings for this build:

- Board: **ESP32C3 Dev Module**
- Flash Size: **4 MB**
- Flash Mode: **DIO** — required, see below
- Partition Scheme: **Minimal SPIFFS (1.9MB APP / 190KB SPIFFS)** for OTA, or
  **Huge APP (3MB No OTA)** for a USB-only flash
- USB CDC On Boot: **Enabled**

### Flash Mode must be DIO

The ESP32 core builds the second-stage bootloader for **QIO** by default. Most
C3 CORE boards carry DIO-only flash, and a QIO bootloader cannot read the
partition table — the board then reboot-loops with:

```
E (24) flash_parts: partition 0 invalid magic number 0xcfcd
E (24) boot: Failed to verify partition table
```

If you see that, set **Flash Mode = DIO** and re-upload. It is not a hardware
fault: the chip, flash and USB are all fine. DIO at 80 MHz works and is the
recommended setting.

## Assembly order

1. Test-fit the OLED in the cover channel. It slides in **from below** and
   rests on the base plate. The 4-pin header is at the bottom edge with the
   pins pointing back into the case. The channel has 0.6 mm clearance per side
   and 0.8 mm behind the PCB, so it should drop in without force and the whole
   lit area should be visible through the window.
2. Drop the ESP32-C3 CORE into its base cradle, micro-USB end against the
   right wall and the antenna at the left. Press it down gently: the two spring
   fingers on the antenna end cam outward and snap over the board edge. It is
   now held without tape or glue. The long board sits forward, under the two
   button towers. Check that the USB opening lines up, then lift one finger
   with a fingernail if you need to remove the board.
3. Press the MPU6050 into its cradle at the **back** of the base, behind the
   ESP32 board, with the X arrow pointing to the front (towards the board).
   The two short-edge fingers snap over it the same way.
4. Solder short pigtails to the OLED, MPU, touch module, buttons and buzzer.
   Feed them through before closing anything up.
5. Stick the TTP223 into its pocket under the lid, **pad side up** against the
   1.0 mm plastic, with VHB or thin double-sided tape. The engraved heart on
   the top marks the touch spot.
6. Drop each plunger into the cover **from inside**: shaft first, up through the
   6.4 mm hole in the lid, until the Ø8.4 flange sits in the Ø8.8 guide bore.
   The flange is wider than the lid hole, so the cap is captive and cannot fall
   out. Do this before fitting the switch.
7. Press a 6x6 switch into each socket from inside the cover, **stem pointing up**
   through the Ø5.2 shoulder ring. Push until the body stops against the ring;
   the four 0.2 mm crush ribs hold it. No glue. The stem now rests on the back
   of the flange and its spring returns the cap after every press. See
   [`../case_360/button_guide.png`](../case_360/button_guide.png). (The author's
   own unit instead uses taller-stem switches with the plungers glued directly
   to the stems — see "If you use 6x6x7 switches" below.)
8. Press each cap: you should feel a clean click and the cap should spring back
   to 2.8 mm above the lid.
9. Slide the buzzer module into its pocket from below, can facing the grille.
10. Fit the cover onto the base and drive the four M3 x 12 screws from below.
11. Flash the firmware (see the sketch header). Use `PartitionScheme=min_spiffs`
    if you want the web OTA upload to work.

## If you use 6x6x7 switches

The model assumes a 6x6x5 switch (`SW_STEM_ABOVE = 1.5`), which gives a 2.8 mm
thick plunger flange. For a 6x6x7 switch, change this line in
`esp32_desk_case_c3.py`:

```python
SW_STEM_ABOVE = 3.5
```

and re-run the generator. The flange thickness is computed from the stem
height (0.8 mm for a 6x6x7), the cap stays captive and the exposed 2.8 mm is
unchanged. If your switch body is wider than 6.2 mm, reduce `SW_RIB` or widen
`SW_BODY`.

## Measure these first

The model is based on common module dimensions, but the OLED glass position,
the switch body and the USB shell vary between batches. Check these before
printing if you want a perfect fit:

1. **`OLED_ACTIVE_BOTTOM`** — distance from the bottom edge of the OLED PCB to
   the bottom of the lit rectangle. It is **10.0 mm** on the probots 0.96"
   module. The window centre is computed from it:
   `WIN_ZC = OLED_Z0 + OLED_ACTIVE_BOTTOM + OLED_ACTIVE_H/2`, with a
   `24.5 x 14.0 mm` window around the `21.7 x 10.9 mm` active area. If your
   module differs, edit `OLED_ACTIVE_BOTTOM` (or `OLED_ACTIVE_W/H`,
   `OLED_W/H`) and regenerate. If the board is a tight fit in the channel,
   increase `OLED_FIT` (0.6 mm per side) or `OLED_BACK_CLEAR` (0.8 mm).
2. **`USB_CUT_H` / `USB_CUT_W`** — the USB opening is a **9.0 x 4.0 mm**
   closed rounded slot centred on the connector shell
   (`USB_CUT_ZC = ESP_ZT + USB_H/2`). That clears the micro-USB shell on the
   CORE board, and also a USB-C shell if you have the other 21 x 51 variant.
   If your cable head is bigger, raise `USB_CUT_W` or `USB_CUT_H` (the slot is
   `USB_CUT_W` wide with `USB_CUT_H` height and 1.5 mm corner radii).
3. **`USB_RELIEF_D`** — how far the inside face of the right wall is recessed
   around the connector (0.8 mm deep, 1.5 mm margin around the slot). The
   board's USB edge sits 0.5 mm from the wall, so this relief gives the shell
   and plug shoulder room without pushing the board back.

Hardware-related parameters:

- **Buttons:** `SW_BODY` (6.2 socket), `SW_RIB` (0.2 crush rib), `SW_STEM_ABOVE`
  (1.5 for 6x6x5, 3.5 for 6x6x7), `PL_OUT` (2.8 exposed) and `PL_FLANGE_D` /
  `PL_GUIDE_D` / `PL_SHAFT_D` / `PL_HOLE_D` for the captive plunger.
- **Cradles:** `CRADLE_GAP` (0.15 around each PCB), `FINGER_T` (1.0),
  `FINGER_SLOT` (0.9), `HOOK_OVER` (0.45 over the board top), `HOOK_CLEAR`
  (0.10 above the board). The ESP32-C3 CORE fingers are on the antenna (left)
  short edge and use a thinner 0.8 mm finger with a 1.3 mm slot, because there
  are only 2.5 mm between the board and the left wall; the slot opens to the
  base edge. The MPU fingers are on its short edges at the back.

All are in the parameter block at the top of `esp32_desk_case_c3.py`.

## Notes on the design

- The cover prints upside-down so the top face, button towers, buzzer pocket
  and screw bosses all grow upward with no supports.
- **Glue-free buttons:** each tower has a 6.2 mm square socket with four 0.2 mm
  crush ribs. The switch is a light press fit from below and stops on a 0.8 mm
  shoulder ring with a Ø5.2 stem hole. The printed plunger is inserted from
  inside the cover; its Ø8.4 flange is trapped under the Ø6.4 lid hole in a
  Ø8.8 guide bore, and the switch stem pushes it back up after every press.
  That is why there is no glue on the buttons any more.
- **Glue-free boards:** the base has a locating pocket for each board plus
  in-plane cantilever fingers cut into the 2.5 mm base plate. Each finger has a
  45° ramp and a 0.45 mm hook that snaps over the PCB edge (0.1 mm clearance
  above the board top). To remove a board, lift the finger tip with a
  fingernail. The 51 mm ESP32-C3 CORE sits forward in the base, under the
  button towers; the MPU6050 sits in a second cradle at the back, behind it.
  The eight cooling vents moved to the narrow strip between the OLED channel
  and the front edge of the board.
- **OLED window:** the window is derived from the **lit area**, not the glass
  outline, so the bottom of the display is no longer hidden behind the frame.
  The channel has 0.6 mm clearance per side, 0.8 mm behind the PCB and a 1.0 mm
  back lip.
- **USB opening:** closed 9.0 x 4.0 mm rounded slot through the right wall,
  centred on the micro-USB shell, with a 0.8 mm deep internal relief pocket.
  The opening is smaller than the old USB-C slot and sits lower, because the
  CORE board's connector is on a 1.6 mm PCB in a 0.5 mm recess.
- The touch pocket leaves 1.0 mm of plastic over the TTP223 pad. Too much more
  and the sensor gets sluggish; too much less and the top may flex or crack.
- The four corner bosses have light L-ribs above the screw pilots, so the
  corners stay stiff without filling the whole column.
