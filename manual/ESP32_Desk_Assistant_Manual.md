# Cute Desk Assistant

### Build, wiring and user manual - v4.10

![The 128×64 face, running on the device](assets/face_demo.gif)

A tiny desk companion built from an **ESP32-C3 CORE** board (21 × 51 mm, micro-USB), a **128×64 OLED**, an **MPU6050/6500** motion sensor, a **touch pad**, **two buttons** and a **buzzer**. It shows a pair of expressive eyes that follow tilt, blink, sleep and react to being petted — and it also works as a clock, alarm, calendar, stopwatch, timer, Pomodoro focus timer, weather display, mini drawing canvas and a one-button game.

Everything is configured from the device or from the web studio on your phone/PC. No app, no cloud account, no Wi-Fi manager: the firmware talks to Open-Meteo for weather and to an NTP server for time.

---

## Contents

1. [Quick start](#quick-start)
2. [What you need](#what-you-need)
3. [Wiring](#wiring)
4. [Assembly](#assembly)
5. [Software setup](#software-setup)
6. [First boot](#first-boot)
7. [Controls and gestures](#controls-and-gestures)
8. [The fourteen pages](#the-fourteen-pages)
9. [Settings menu](#settings-menu)
10. [Web studio](#web-studio)
11. [Wi-Fi setup](#wi-fi-setup)
12. [Things to try (demonstration)](#things-to-try-demonstration)
13. [Troubleshooting](#troubleshooting)
14. [Serial commands and API](#serial-commands-and-api)
15. [Specifications](#specifications)
16. [Customising](#customising)

---

## Quick start

If the device is already built and flashed:

1. Plug in the USB cable. The screen shows **CUTE DESK / ASSISTANT**, then **Calibrating / Keep still...** Put it flat and do not move it for a few seconds.
2. Wait for **Ready!** and the eyes.
3. Tap **B1** (the right-hand button, **GPIO21**, header pin 8) to move to the next page.
4. Double-tap **B1** to go back one page. Triple-tap **B1** for settings.
5. Hold **B1 for 3 seconds** to start the Wi-Fi setup hotspot. Join **CuteDeskAssistant** with the password shown on the OLED, then open **http://192.168.4.1**.
6. Once joined to your network, open the IP shown on the **WI-FI** page (for example `http://192.168.0.2`). The full web studio is there.

> **Two-button build:** both buttons are fitted and working, including the second button (B2, **GPIO20**, header pin 9). On this unit both are the taller-stem 6×6 tactile type with the case plungers glued straight to the stems — electrically they are the same momentary switches to GND as before. B1's double/triple-tap shortcuts are kept as a redundant alternative, so every page and the settings menu are still reachable with B1 alone.

---

## What you need

### Required

| Part | Notes |
|---|---|
| **ESP32-C3 CORE, contracted version** | 21 × 51 mm, micro-USB, 4 MB flash, native USB (no serial chip). Firmware is built for `esp32:esp32:esp32c3`. |
| **SSD1306 OLED, 128×64, I²C** | 0.96" module, address `0x3C`. Some batches use `0x3D`; see troubleshooting. |
| **MPU6050 or MPU6500** | GY-521 breakout is the common one. Address `0x68` when `AD0` is tied to GND. |
| **TTP223 touch module** | Digital output, active HIGH. A bare capacitive pad can be used instead with a compile switch. |
| **2 × momentary push buttons** | 6×6 mm tactile switches. The case sockets take 6×6×5 as designed; this unit uses the taller-stem type with the plungers glued directly to the stems (same wiring). Both are wired. |
| **Active buzzer module** | 3.3 V, active-low trigger (the common 8550 PNP module). |
| **Micro-USB cable and 5 V supply** | A data cable is needed for the first flash. |
| **Wire, solder, heat-shrink** | 30 AWG silicone wire is comfortable for the module pads. |

### Optional

- The reference enclosure: the **ESP32_Desk_Case_C3**, 57.3 × 51.3 × 42.1 mm outside (54 × 48 × 42 mm inside), USB power only, with a 9 × 4 mm micro-USB opening. STLs are in the `ESP32_Desk_Case_C3/out/` folder.
- A Li-ion cell + TP4056 charger + MT3608 boost module **only if you design a different enclosure**. The reference case has no room for a cell, and the battery gauge is compiled out by default (`// #define ENABLE_BATTERY 1`).
- A 4-pin I²C header or JST connectors if you want to unplug the display/IMU.

### Tools

Soldering iron with a fine tip, flux, side cutters, multimeter, thin double-sided foam tape (TTP223 only), and a USB port you can reach.

---

## Wiring

![Wiring card: every module pin and the board header pin it goes to](assets/wiring.png)

![ESP32-C3 CORE header, 21 × 51 mm: the pins used by this build](assets/pinout.png)

### Pin map

The CORE board has two 16-pin rows, numbered 1–16 (left) and 17–32 (right) in the diagram, which is drawn with the micro-USB at the bottom and the antenna at the top.

> **Trust the silk names over the pin numbers.** The numbers follow the vendor's pinout table for this board, but silk print varies between batches (some say `GPIO21`, some `UART0_TX`). Before you solder, find the label printed next to the pad; the GPIO column below is what the firmware actually uses.

| Signal | GPIO | Header pin | Silk / row | Goes to |
|---|---|---|---|---|
| I²C SDA | GPIO4 | 28 | `GPIO04`, right row | OLED `SDA`, MPU `SDA` |
| I²C SCL | GPIO5 | 27 | `GPIO05`, right row | OLED `SCL`, MPU `SCL` |
| Touch input | GPIO10 | 21 | `GPIO10`, right row | TTP223 `I/O` |
| B1 — forward/action | GPIO21 | 8 | `UART0_TX`, left row | One leg of B1; other leg to GND |
| B2 — back | GPIO20 | 9 | `UART0_RX`, left row | One leg of B2; other leg to GND |
| Buzzer | GPIO3 | 20 | `GPIO03`, right row | Buzzer module `I/O` |
| 3.3 V | 3V3 | 13, 18, 26 | `3.3V` | All module `VCC` |
| Ground | GND | 1, 7, 14, 17, 25, 32 | `GND` | All module `GND` |
| 5 V | 5V | 16, 31 | `5V` | USB VBUS — **not used by any module** |

> **GPIO20/21 are the hardware UART0 pins**, brought out as pins 8 and 9. The build must have **USB CDC On Boot = Enabled**. Then `Serial` uses the native USB port (GPIO18/19) and GPIO20/21 are free for the buttons. If CDC is off, the buttons fight the serial console.

> **Headers are optional.** The CORE board ships with the 2 × 16 headers loose. This case grips the plain PCB, so solder short pigtails to the castellated pads or fit the headers on the component side only. Pins under the board would hold it off the pocket floor.

### Module-by-module

**OLED (SSD1306, 128×64, `0x3C`)**

| OLED pin | Connect to |
|---|---|
| GND | GND |
| VCC | 3V3 |
| SCL | GPIO5 |
| SDA | GPIO4 |

The pin order varies between batches — always read the labels printed on the module, not the order in a photo.

**MPU6050 / MPU6500 (GY-521, `0x68`)**

| MPU pin | Connect to |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | GPIO5 |
| SDA | GPIO4 |
| AD0 | GND |
| INT | not connected |

`AD0` **must** go to GND. Floating, the module answers at `0x69` and the firmware will report **No IMU found**.

**TTP223 touch module**

| TTP223 pin | Connect to |
|---|---|
| VCC | 3V3 |
| GND | GND |
| I/O | GPIO10 |

Leave the **A** and **B** mode pads unsoldered. That gives a momentary, active-HIGH output. If you use a bare capacitive pad instead, set `TOUCH_IS_CAPACITIVE_PAD` to `1` in the sketch and connect the pad to GPIO10.

**Buttons**

| Button | Position (seen from the front) | One leg | Other leg |
|---|---|---|---|
| B1 (forward) | right button | `UART0_TX` / GPIO21, pin 8 | GND |
| B2 (back) | left button | `UART0_RX` / GPIO20, pin 9 | GND |

The firmware enables the internal pull-up, so no resistor is needed. Solder the **diagonally opposite** legs: the two legs on the same long side are internally joined and would read as permanently pressed.

**Buzzer**

| Buzzer module pin | Connect to |
|---|---|
| VCC | 3V3 |
| GND | GND |
| I/O | GPIO3 |

The default is an **active-low** module: pulling the I/O pin LOW sounds it. If your module is active-high, either send `i` in the serial monitor to invert the trigger or change `buzzerActiveLow` in the sketch.

### Wiring rules

1. **Every VCC goes to 3V3, never 5V.** The ESP32-C3 is not 5 V tolerant. The OLED, MPU and touch module are 3.3 V parts.
2. **All grounds are one bus.** The board has six GND pins (1, 7, 14, 17, 25, 32); bring every module ground back to the nearest one.
3. **Keep the antenna clear.** Do not run wires or place metal over the zig-zag antenna at the end of the board away from the micro-USB socket. The case holds that end with two small plastic fingers and leaves the space above it open.
4. **Twist SDA with GND and SCL with GND** if the wires are longer than about 10 cm. 400 kHz I²C is fast; long loose wires cause random display resets.
5. **Check for solder bridges before powering.** The CORE pads are close together. A 5V-to-3V3 bridge can kill the board.
6. **Do not feed 5V into the 3.3V pin.** Power the board from micro-USB, or from a proper 5 V source into `5V` (pins 16 or 31).

### Before you power on

- [ ] No continuity between **5V** and **3V3**.
- [ ] No continuity between **3V3** and **GND**.
- [ ] OLED and MPU are on **3V3**, not 5V.
- [ ] MPU `AD0` is on **GND**.
- [ ] Buttons read open when released and short to GND when pressed.
- [ ] Buzzer `I/O` is on **GPIO3** (not 5V).
- [ ] Nothing is shorting the antenna area.

---

## Assembly

The reference enclosure is the small **ESP32_Desk_Case_C3** printable case. It
is USB powered and holds only the parts this firmware uses: the board, OLED,
MPU6050, TTP223, two 6×6 switches and the buzzer module. The STL files live in
the `ESP32_Desk_Case_C3/out/` folder.

![Assembled case: OLED window on the front, touch heart and two button caps on top, buzzer grille at the back](assets/case_iso.png)

### Print the case

| File | Part | Size | Print |
|---|---|---|---|
| `cover_print.stl` | Shell (cover) | 57.3 × 51.3 × 42.1 mm | **Upside-down**, top face on the bed, no supports |
| `base.stl` | Bottom plate with snap-in cradles | 53.5 × 47.5 × 4.3 mm | Flat, countersinks facing up |
| `buttons.stl` | Two captive plungers | 8.4 × 8.4 × 7.2 mm each | Flange on the bed, no supports |

The inside envelope is 54 × 48 × 42 mm, with 1.6 mm walls, 1.6 mm top and a
2.5 mm base plate. The 51 mm CORE board needs the full inside width, so it sits
forward under the button towers; the MPU6050 moves to a second cradle behind
it. Print in PLA or PETG with a 0.4 mm nozzle and 0.2 mm layers,
3 perimeters, 4 top/bottom layers and 15–20 % gyroid infill.

The cover is designed to print upside-down so the top face, button towers,
buzzer pocket and screw bosses all grow upward without supports. If your
printer bridges poorly, add a small support **only** under the OLED window.

### Hardware

- 4 × **M3 × 12 mm countersunk** (flat-head) self-tapping screws. The pilots
  are 2.5 mm diameter and 12 mm deep; longer screws bottom out.
- 2 × **6 × 6 × 5 mm** tactile switches, body 6.0–6.2 mm wide (press-fit socket,
  no glue). A 6 × 6 × 7 switch also fits after setting `SW_STEM_ABOVE = 3.5` in
  `esp32_desk_case_c3.py` and regenerating.
- Thin double-sided tape or VHB for the TTP223 only.
- Optional: a small foam pad behind the OLED to stop it rattling. The ESP32-C3
  and MPU6050 need neither tape nor glue.

### Assembly order

1. **Test-fit the OLED in the cover.** It slides in **from below** and rests on
   the base plate; the channel has 0.6 mm clearance per side and 0.8 mm behind
   the PCB. The 4-pin header is at the bottom edge with the pins pointing back
   into the case. Check that the whole lit area is visible through the window.
2. **Drop the ESP32-C3 CORE into its base cradle**, micro-USB end against the
   right wall and the antenna at the left. It runs almost the full inside width,
   forward under the button towers. Press down gently: the two spring fingers on
   the antenna end cam outward and snap over the board edge. Plug in a cable and
   check that the opening lines up. To remove the board, lift one finger tip with
   a fingernail.
3. **Press the MPU6050 into its cradle at the back of the base**, behind the
   ESP32 board, with the X arrow pointing to the front. Its two short-edge
   fingers snap over it.
4. **Solder short pigtails** to the OLED, MPU, touch module, buttons and
   buzzer. Feed them through before closing anything up.
5. **Stick the TTP223 into the pocket under the lid**, pad side up against the
   1.0 mm plastic, with VHB or thin double-sided tape. The engraved heart on
   the top marks the touch spot.
6. **Drop each plunger into the cover from inside**: shaft first, up through the
   6.4 mm hole in the lid, until the Ø8.4 flange sits in the Ø8.8 guide bore.
   The flange is wider than the hole, so the cap is captive. Do this **before**
   fitting the switch.
7. **Press a switch into each socket from inside the cover**, stem pointing up
   through the Ø5.2 shoulder ring. Push until the body stops on the ring; the
   four 0.2 mm crush ribs hold it. No glue. The stem rests on the back of the
   flange and its spring returns the cap after every press.
8. **Press each cap**: you should feel a clean click and the cap should spring
   back to 2.8 mm above the lid.
9. **Slide the buzzer module into its pocket from below**, can facing the
   9 × 3 grille in the lid.
10. **Fit the cover onto the base** and drive the four M3 × 12 screws from
    below.
11. **Flash the firmware** (see Software setup), then close the case.

### Glue-free button stack

![Button stack in the lid: captive flange, shoulder ring and press-fit socket](assets/button_assembly.png)

Nothing on the button is glued:

- **Flange:** the Ø8.4 flange sits in the Ø8.8 bore under the lid. It cannot
  fall out through the Ø6.4 lid hole, and the Ø6.0 shaft is what you press.
- **Shoulder ring:** the 0.8 mm ring with its Ø5.2 stem hole stops the switch
  body and lets the 3.5 mm stem through.
- **Press-fit socket:** the 6.2 mm square socket has four 0.2 mm crush ribs that
  grip any 6.0–6.2 mm switch body.
- **Return spring:** the switch's own spring pushes the stem up against the
  flange and returns the cap after each click.

### Inside layout

![Dimensioned top view of the case: OLED at the front, buttons left and right of it, the 51 mm ESP32-C3 CORE across the middle under the buttons, MPU6050 behind it, touch module in the middle, buzzer at the back, micro-USB through the right wall](assets/case_plan.png)

- **OLED** sits against the front wall behind the visor window, glass facing out.
- **Buttons** are at the front of the top, left and right of the OLED: left = B2 (back), right = B1 (forward).
- **ESP32-C3 CORE** snaps into the cradle across the middle of the base, micro-USB to the right; the socket exits the right wall through the 9.0 × 4.0 mm opening.
- **MPU6050** snaps into the cradle at the back of the base, behind the board, X arrow to the front.
- **TTP223** is taped under the heart in the lid.
- **Buzzer** hangs from the lid at the back, above the MPU, under the grille.
- **Cooling vents** are in the narrow strip between the OLED channel and the front edge of the board.

### Fitting notes

- The TTP223 works through the 1.0 mm lid. More than about 3 mm of plastic makes it sluggish; less can let the top flex and crack.
- The OLED is held by side rails, back lips and top stops. It is not screwed in.
- The OLED window is derived from the lit area (bottom of the lit rectangle 10 mm above the PCB bottom), so the bottom row of text is no longer hidden. The channel has 0.6 mm clearance per side.
- The USB opening is a closed 9.0 × 4.0 mm rounded slot centred on the connector shell, with a 0.8 mm relief pocket on the inside face so the plug shoulder clears the wall. It clears both the micro-USB shell on this board and a USB-C shell on the other 21 × 51 variant. Do not pull the board back with the cable.
- The 51 mm board leaves only about 3 mm between the OLED channel and its front edge. Route the OLED pigtails sideways in that gap and keep the header pins from pressing on the board.
- Do not cover the buzzer grille with tape; it becomes very quiet.
- Support the OLED PCB at the corners, never press on the glass.

---

## Software setup

### 1. Install the ESP32 core

In Arduino IDE 2.x:

1. **File → Preferences → Additional boards manager URLs** — add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. **Tools → Board → Boards Manager**, search **esp32** by Espressif, install it.
   This build was tested with **esp32 core 3.3.12**; 3.x is required.
3. **Tools → Manage Libraries**, install **Adafruit GFX Library** and **Adafruit SSD1306**. Accept the **Adafruit BusIO** dependency when prompted.

`WiFi`, `WebServer`, `ESPmDNS`, `Preferences`, `DNSServer` and `Update` come with the ESP32 core.

### 2. Open the sketch

The project is two files in one folder:

```
cute_esp32_assistant_v4/
├── cute_esp32_assistant_v4.ino   ← main firmware
└── matrix_ui.h                   ← web studio, canvas, Wi-Fi portal
```

Open `cute_esp32_assistant_v4.ino`. `matrix_ui.h` must sit in the same folder; Arduino will not find it anywhere else.

### 3. Board settings

| Setting | Value |
|---|---|
| Board | **ESP32C3 Dev Module** |
| USB CDC On Boot | **Enabled** |
| CPU Frequency | 160 MHz |
| Flash Size | **4 MB** |
| Flash Mode | **DIO** |
| Flash Frequency | 80 MHz |
| Partition Scheme | **Minimal SPIFFS (1.9 MB APP / 1.9 MB SPIFFS)** |
| Upload Speed | 921600 (fall back to 115200 if uploads fail) |
| Port | The COM port that appears when you plug the board in |

> **Flash Mode must be DIO.** C3 CORE boards have DIO-only flash. With QIO the bootloader cannot read the partition table and the board reboot-loops with `partition 0 invalid magic number`.

> **Partition Scheme must have an OTA slot.** `min_spiffs` gives 1.9 MB per app slot and keeps web OTA working. `huge_app` also fits, but it has no second slot, so OTA is not available — USB flashing only.

### 4. Compile and upload

Press **Verify** first, then **Upload**. A healthy build reports about:

```
Sketch uses 1,395,627 bytes (70%) of program storage space.
Global variables use 51,272 bytes (15%) of dynamic memory.
```

If the upload cannot connect:

1. Hold **BOOT** (the small button on the board).
2. Tap **RST**, then release **BOOT**.
3. Upload again.

If it still fails, lower the upload speed to **115200** and try a different micro-USB cable. Many charge-only cables have no data lines.

### 5. Serial monitor

Open **Tools → Serial Monitor** at **115200 baud**. With USB CDC enabled you should see:

```
CUTE DESK ASSISTANT
...
Boot TZ: IST
Boot clock: 14:35
Calibrating: Keep still...
Setup complete!
WiFi trying: Manoj Hegde
WiFi event: got IP 192.168.0.2
WiFi connected
IP: 192.168.0.2
RSSI: -35
```

`Boot TZ` is the saved timezone. `Boot clock` is the local time kept across a reset. If it says `waiting for NTP`, the clock will set after Wi-Fi connects.

### 6. Command-line build (optional)

```powershell
arduino-cli compile --upload -p COM5 `
  --fqbn "esp32:esp32:esp32c3:PartitionScheme=min_spiffs,CDCOnBoot=cdc,FlashSize=4M,FlashMode=dio" `
  "C:\path\to\sketch_nov26a"
```

---

## First boot

1. **Splash** - `CUTE DESK / ASSISTANT`.
2. **Motion sensor** — `Initializing / Motion Sensor...`, then `Calibrating / Keep still...`.
   Put the device flat and leave it alone. If it detects movement it prints `Device moved during calibration, retrying...` and starts again.
3. **Wi-Fi** — it tries the last working network first, then the other saved networks, 10 seconds each.
4. **Clock** — time is set by NTP. The default timezone is **IST**; change it in settings or on the web.
5. **Ready** — `Ready! :)` and the eyes.

If no saved network answers, the device opens the **CuteDeskAssistant** hotspot automatically. If the IMU is missing it prints `No IMU found / Continuing...`; the eyes still work, but tilt-following and shake reactions are disabled.

> **Calibration tip:** the MPU is calibrated from the resting 1 g vector, so it works with genuine and clone modules. If calibration fails, motion is disabled rather than left running with a bad baseline. Recalibrate from the **MOTION** page with B2 hold, or power-cycle and keep still.

---

## Controls and gestures

### B1 — forward button (GPIO21)

| Gesture | What it does |
|---|---|
| **Tap** | Next page — the page changes the instant you release |
| **Double-tap** | Previous page. The first tap moves forward, the second snaps back one page from where you started (second press within 0.6 s) |
| **Triple-tap** | Open the settings menu (0.6 s between taps) |
| **Hold 1 s** | On the eyes page: open settings. On any other page: jump back to the eyes. On the alarm page: toggle that alarm on/off. |
| **Hold 3 s** | Start the Wi-Fi setup hotspot |
| **Hold 10 s** | Forget all saved Wi-Fi networks and reboot into setup mode |
| **Hold 1.5 s on the game page** | Leave the game and return to the eyes |
| **Tap while the alarm rings** | Snooze for 9 minutes |
| **Hold 0.7 s while the alarm rings** | Stop the alarm for good |

On the game page the button belongs to the game: a tap jumps, and a 1.5 s hold exits. You cannot page through while playing.

Every B1 click beeps on release and the page changes there and then — there is no waiting for the double-tap window to close. If a second press follows within 0.6 s, the firmware treats it as "back": it snaps to the page before the one you started from, without a second wipe. The window is deliberately long, because a stiff case button or a sticky plunger often needs 300-400 ms between clicks.

#### Response timings

| Gesture | Time | What you notice |
|---|---|---|
| Contact debounce | 40 ms | A tap is registered 40 ms after the contact settles |
| Single tap | instant | Beep and page change on release; a 150 ms wipe reveals the page |
| Double-tap | second press within 0.6 s | You see the next page, then it snaps back one |
| Triple-tap | third press within 0.6 s of the second | Settings menu (the page underneath is restored) |
| B1 hold | 1.0 s | Eyes page, or settings from the eyes page |
| Wi-Fi portal | 3.0 s | Setup hotspot starts |
| Forget Wi-Fi | 10.0 s | Networks erased, device reboots |
| B2 tap | 40 ms debounce | Previous page |
| B2 double-tap | second press within 250 ms | Eyes ↔ last info page |
| B2 hold | 0.7 s | Context action for the page |
| Touch tap | on release, 40 ms debounce | Expression / page action |
| Touch hold | 0.65 s (pages) / 1.2 s (eyes = petting) | Stopwatch reset, timer start, petting |
| Alarm ringing | tap = snooze, 0.7 s hold = stop | Snooze 9 min or silence |

A tap acts the moment you release, so the beep and the page arrive together. The only visible cost of the 0.6 s window is that a double-tap shows the next page for a moment before snapping back to the previous one.

### B2 — back button (GPIO20)

Both buttons are fitted and working. A sticking or over-tight plunger can still hold B2 shut, so if the pin never goes high in the first 3 s after boot, the firmware blocks B2 and the B1 + B2 chord until B2 is seen released — a B1 hold is never mistaken for the chord, every page and the settings menu still work from B1 alone meanwhile, and that first release does not count as a tap. Gestures:

| Gesture | What it does |
|---|---|
| **Tap** | Previous page |
| **Double-tap** | Eyes ↔ last info page; on the alarm page, next alarm slot; in the game, start/restart |
| **Hold 0.7 s** | Context action for the current page (see the page table) |
| **B1 + B2 hold** | Settings menu (redundant with B1 triple-tap) |

### Touch pad (GPIO10)

| Where | Gesture | Action |
|---|---|---|
| Eyes | Tap | Next expression (Normal → Happy → Angry → … → Hopeful) |
| Eyes | Hold ~1.2 s | Petting: heart eyes, blush and a soft purr; release restores the face |
| Clock, Wi-Fi, weather, forecast, motion, system | Tap | Return to the eyes and advance the expression |
| Stopwatch, timer, focus, alarm, calendar | Tap | The page action: start/pause, cycle preset, adjust the alarm, next month |
| Stopwatch | Tap | Start / stop |
| Stopwatch | Hold | Reset |
| Timer | Tap | Cycle preset; start / pause while running |
| Timer | Hold | Start, or reset while running |
| Focus | Tap | Start / pause |
| Focus | Hold | Reset |
| Alarm | Tap | +1 on the selected field |
| Alarm | Hold | Next field (hour → minute → days) |
| Calendar | Tap | Next month |
| Calendar | Hold | Jump back to the current month |
| Canvas | Tap | Cycle Draw → Text → animations |
| Game | Tap | Flap |
| Game | Hold 1.5 s | Leave the game |
| Ringing alarm | Tap | Snooze 9 minutes |

A first touch on a sleeping or dimmed screen only wakes it; it does not also change the expression.

---

## The fourteen pages

![Screen tour: all fourteen pages in order, drawn at 128×64 with the device's 5×7 font](assets/screen_tour.png)

The pages are in this order. B1 tap moves forward; B2 tap or B1 double-tap moves back.

### 1. EYES

The face. Eyes follow the tilt of the device with spring physics and a little idle drift: lean the device left and the eyes look left, lean it right and they look right — and the whole face (brows, mouth, cheeks) leans up to 6 px with them, so the head turns as well as glancing; sparkles, sweat drops and other accessories stay put. It blinks at random, double-blinks occasionally, and switches expression behind a blink.

- **Touch tap** cycles the 24 expressions. A tap also takes the face out of Auto, so the one you stop on stays.
- **Touch hold** pets it: heart eyes, blush, and a purr every 1.4 s.
- **Shake** the device for a surprised/excited reaction.
- **Tilt** it: the pupils follow the lean direction, clamped so they stay inside the eyes.
- **Weather** drives the face too: clear day is Cool, clear night is Sleepy, partly cloudy is Happy, overcast is Normal, rain is Crying, fog is Bored, a thunderstorm or bitter cold is Anxious, snow is Excited, and a 40 °C afternoon is Sleepy. It only changes when the sky actually changes, and it leaves a face you picked by hand alone for a minute.
- **Auto** in the web studio lets the face move on by itself. The interval starts at **0 s**, which means *weather only*: the face still follows the sky, but never cycles on its own. Set 5–120 s to have it wander through all 24 faces.
- After 60 s without interaction it dozes off (sleepy eyes with floating Z's); the animation still runs at full rate. The OLED dims after 3 minutes (20 s at night if night auto-dim is on). Any touch or button wakes it.

![All 24 expressions, drawn with the implemented style-A eyes and the little “w” cat mouth](assets/expressions.png)

The order the face cycles in is: Normal, Happy, Angry, Surprised, Sleepy, Love, Wink, Confused, Crying, Cool, Starstruck, Bored, Excited, Suspicious, Dizzy, Shy, Smug, Anxious, Relieved, Proud, Curious, Playful, Grumpy and Hopeful.

### 2. CLOCK

Big local time, date, outdoor temperature, a seconds sweep and a “percent of the day” readout. 24-hour or 12-hour is a setting.

- Tap **B1** to leave; **B2 hold** toggles 12/24 h. (There is also a CLOCK item in settings.)
- If the clock says **NO TIME**, it has not reached NTP yet. Connect Wi-Fi or hold B1 3 s for the portal.

### 3. ALARM

Three alarm slots, each with hour, minute and a day preset (Every day, Weekdays, Weekends).

- **Touch tap** adds 1 to the selected field. **Touch hold** moves to the next field.
- **B1 hold** toggles the slot on/off.
- **B2 double-tap** moves to the next slot.
- A ringing alarm: **B1 tap** or **touch** snoozes 9 minutes; **B1 hold 0.7 s** stops it. It also gives up by itself after 1 minute.
- The alarm ignores mute and quiet hours. Snooze is shown as `SNOOZED 9 MIN`.

### 4. CALENDAR

A real month grid with today highlighted. Set an optional event in the web studio and the header becomes a countdown: `TODAY`, `3D`, or `5D AGO`.

- **Touch tap** next month; **touch hold** back to today.
- **B2 hold** previous month.
- The month grid is calculated locally; it works without Wi-Fi once the clock is set.

### 5. STOPWATCH

Centisecond stopwatch with a ring gauge and three laps.

- **Touch tap** start/stop; **touch hold** reset.
- **B2 hold** records a lap; the last and best lap are shown at the bottom for a few seconds.

### 6. TIMER

Countdown timer with presets of 1, 3, 5, 10, 15, 30 and 60 minutes. The default is 5 minutes.

- **Touch tap** cycles the preset when idle; starts when ready; pauses/resumes while running.
- **Touch hold** starts, or resets while running.
- **B2 hold** adds one minute at any time.
- When it ends it flashes **TIME UP / 00:00** and beeps (mute is respected; quiet hours are not, because you set it on purpose).
- The web studio can set any value from 1 to 120 minutes.

### 7. FOCUS

A Pomodoro timer: 25 minutes work, 5 minutes break, and a 15-minute long break after every fourth completed session. The seven small bars are the last seven days.

- **Touch tap** start/pause; **touch hold** reset.
- **B2 hold** skips to the next phase.
- Completed sessions are counted per day and survive a reboot.

### 8. WI-FI

Shows the current SSID, IP address, RSSI, quality word and a signal meter.

- When the setup portal is on, this page switches to **SETUP PORTAL**: AP name, password and `http://192.168.4.1`.
- **B2 hold** reconnects.
- **B1 hold 3 s** starts the portal; **B1 hold 10 s** forgets all networks and reboots.

### 9. WEATHER

Current conditions for the place in the header. The header starts as **Bengaluru** and changes to whatever city you search in the web studio, for example **Mumbai**. The page shows temperature, description, feels-like, humidity, wind, a moon icon at night, and a LIVE/OLD/SYNC tag. Weather is refreshed every 15 minutes.

- **B2 hold** requests a refresh now.
- `NO WEATHER` with a reason means the API was unreachable; the last good data stays on screen with an **OLD** tag.
- A rain alert can be enabled in the web studio; night auto-dim uses the API's `is_day` flag.

### 10. FORECAST

Three day rows — tomorrow, the day after and the third day — each with the weekday label, an icon, high/low and chance of rain. The chip in the corner is the European AQI, colour-coded.

- **B2 hold** refreshes both weather and forecast.
- Without a synced clock the labels read `TMR`, `+2`, `+3`.

### 11. CANVAS

The whole 128×64 panel becomes a canvas. From the web studio you can draw with pen, eraser, line, rectangle, box, circle, disc and flood fill; upload an image (fitted and dithered to 1-bit); send scrolling text; or run one of seven animations. Four 1 KB slots keep pictures in flash.

- **Touch tap** cycles Draw → Text → animations.
- **B2 hold** does the same cycle.
- Drawing is done from the web studio; this page just displays the result.

### 12. MOTION

A bubble level: roll, pitch and a dot that follows the tilt. The IMU name is shown in the header.

- **B2 hold** recalibrates. Keep the device still while it does.
- If it says **NO SENSOR**, the I²C wiring or `AD0` is wrong, or the module did not answer at `0x68`.

### 13. SYSTEM

Four cards: free heap, minimum free heap, uptime and **CHIP** — the ESP32's on-die temperature sensor, not room temperature. Handy for spotting a warm enclosure or a busy loop. The top-right chip is RSSI, or `NO WIFI`.

Free heap should stay well above ~100 KB. The chip figure is normally 40–60 °C on a desk and climbs a few degrees while the radio is busy; anything near 80 °C means the case is too closed.

### 14. GAME

A tiny one-button dinosaur runner: jump the cacti and see how far you get. The first obstacle is delayed and the opening speed is gentle, so the first few points are easy — then the speed climbs (95 → 305 px/s), the gaps between cacti tighten, double clusters appear from 25 points and triple clusters from 80.

- **Tap B1 or the touch pad** to jump. The first tap starts a run (with a hop); a tap after game over starts again.
- **Hold B1 or touch for 1.5 s** to leave the game and return to the eyes.
- **B2 tap** pauses/resumes; **B2 double-tap or hold** starts a new run.
- Best score is stored in flash and shown on the game-over screen.

> The game is deliberately the last page, so leaving it wraps back to the eyes.

---

## Settings menu

Open with **B1 triple-tap**, **B1 hold on the eyes page**, or **B1 + B2 hold**. Close with **B1 hold** (or B2 hold).

| Gesture | Action |
|---|---|
| **B1 tap** | Change the selected value |
| **B1 double-tap** | Next item |
| **B1 hold** | Exit |
| **B2 tap** | Next item |
| **B2 hold** | Exit |

| Item | Values |
|---|---|
| **BRIGHTNESS** | Steps through 20 %, 40 %, 60 %, 80 %, 100 % |
| **CLOCK** | 24H / 12H |
| **BUZZER** | ON / OFF (UI beeps; alarms still ring) |
| **QUIET** | ON / OFF. Default 22:00–07:00; set the start/end hours in the web studio. UI beeps are muted, alarms and timers still sound |
| **TIMEZONE** | IST, UTC, LON, BER, NYC, LAX, SYD, TOK. Applies immediately and is saved |
| **EXIT** | Closes the menu |

Settings are written to flash with a short debounce, so a rapid burst of changes costs one commit. Timezone changes are committed immediately so a reset cannot revert them.

---

## Web studio

![The web studio in Draw mode. Under the live preview: the Device page switcher and the 24-face picker](assets/web_studio.jpg)

Open `http://<device-ip>/` (on most networks `http://esp32-matrix.local/` also works) from the same network. The header shows the current page, Wi-Fi strength, alarm state and free heap. The large preview is a live copy of the OLED; the **Pixels / LED matrix** switch only changes the preview style.

### Device

The **Device** card is the remote control:

- **Page buttons** — jump straight to any of the fourteen pages. The device changes page immediately, even if it is across the room.
- **Status line** — IP address, uptime, chip temperature, free heap, reset reason and firmware version.
- **Restart** — reboots the assistant (asks first).
- **Refresh weather** — forces a fetch now instead of waiting for the 15-minute timer.

> **Web admin login:** Restart, firmware OTA and every Wi-Fi change (save/connect/remove/forget) ask for a browser login — username `admin`, password is the `WEB_PASS` value compiled into the sketch (default `admin` on this unit; change `WEB_PASS` in `sketch_nov26a.ino` and reflash to change it). Everything else in the web studio stays open.

### Face picker

All 24 expressions as a button grid, with the current face named above it.

- Tap a face to show it. This switches **Auto** off, so the face stays.
- **Auto** + an interval in seconds makes the face wander through the list on its own (5–120 s). **0 s is the default and means weather only**: the face still follows the sky, but never cycles by itself.
- Touch, B2 holds and `Find my device` also drop out of Auto; tick **Auto** again to resume.

### Weather location

Type a city and press **Search**. The device asks Open-Meteo's geocoding service for the best match, saves the latitude, longitude and place name in flash, and reloads the forecast. The card shows the current place; the WEATHER page header uses the same name. Searching a city needs Wi-Fi, but the saved place survives reboots.

### Draw

- **Pen, eraser, line, rect, box, circle, disc, fill**
- Brush size 1–6 px
- **Clear, Invert, arrows, Flip H, Flip V**
- Presets: Heart, Smile, Eyes, Frame, Checker
- **Upload image…** — fitted to 128×64, dithered to black and white, then sent to the OLED

### Text

Up to 63 printable ASCII characters, size 1–6, optional always-scroll and a scroll delay from 15–200 ms per step. Short text can stay still and centred.

### Animate

Seven full-resolution animations: **Heartbeat, Rain, Scanner, Life (Game of Life), Ripple, Spiral, Starfield**, with a 20–400 ms step delay.

### Saved slots

Four 1 KB pictures in flash. Tap a slot to load it; **Save here** stores what the screen shows now. The factory slots are a heart, a smiley, the ESP32 logo and a checkerboard.

![Desk tools lower down the same page: stopwatch, timer, focus, brightness, alarms, quiet hours, time zone, next event, weather location and firmware update](assets/web_tools.jpg)

### Desk tools

- **Device** — page buttons, status line, restart, refresh weather
- **Face picker** — all 24 expressions, Auto and the rotation interval
- **Weather location** — search any city by name
- **Stopwatch** — start, reset, live time
- **Timer** — 1–120 minutes, set/start/reset
- **Focus** — work/break minutes, start/reset, sessions today
- **OLED brightness** — 0–100 %
- **Alarms** — all three slots, day preset, enable and save
- **Quiet hours** — on/off and the hour range
- **Time zone** — apply immediately
- **Next event** — date + label for the calendar countdown
- **Display & alerts** — dim at night, rain alert
- **Find my device** — double beep, surprised face, jumps to the eyes page
- **Change WiFi network** — opens the Wi-Fi setup page (`/wifi`)
- **Firmware update (OTA)** — upload a `.bin` built with an OTA-capable partition scheme (asks for the web admin login first)

Every edit marks the panel **unsaved changes**. Press **Save** (or the card's button) before leaving; the page deliberately does not overwrite what you are typing.

---

## Wi-Fi setup

![The Wi-Fi portal with saved networks](assets/wifi_portal.jpg)

### First-time setup

1. Hold **B1 for 3 seconds**. The **WI-FI** page shows `SETUP PORTAL`, the AP name and password.
2. On your phone/PC, join **CuteDeskAssistant**. The password is `cute-` plus the last four hex digits of the chip MAC, for example `cute-3f2a`.
3. Open **http://192.168.4.1**. The captive-portal DNS usually opens it automatically.
4. Pick a network from the scan list (or type the SSID), enter the password, press **Save & restart**. Save/connect/remove/forget ask for the web admin login (username `admin`, password `WEB_PASS` — see the Device card note above).
5. The device restarts, tries that network first, and falls through the other saved networks if it fails.

The portal stays on for **5 minutes after the device connects**, then switches itself off. The AP+STA mode means the portal still works while the device is connected to your network.

### Saved networks

Up to **four** networks are kept in flash. The list shows each network with:

- **Connect now: <name>** — moves it to the front and restarts, so the clean boot path joins it first
- **Remove** — deletes just that entry
- **Forget all saved networks** — wipes the list and restarts into setup mode

Saving a network makes it the preferred one. If it is unreachable, the boot loop rotates through **all** saved networks and wraps around, 10 seconds each, so one dead entry cannot hide a working one. If the whole list fails, the radio is power-cycled and the setup portal opens.

### Hotspot notes

- The ESP32-C3 is **2.4 GHz only**. It cannot see a 5 GHz hotspot.
- WPA2-Personal works. WPA3-only and captive portals (hotel/airport logins) do not.
- On Android, set the hotspot band to **2.4 GHz** and keep the phone awake while the device joins.
- The IP is shown on the **WI-FI** page. Use that IP in the browser; `http://esp32-matrix.local/` usually works too.
- If the device joined the wrong network, open the portal and press **Connect now** on the right one, or send serial `l` to list and `1`–`4` to prefer an entry.

### Hold-to-forget

Hold **B1 for 10 seconds**. You will see `Forgetting WiFi networks...` on serial; the device erases the list and restarts into setup mode. This is the recovery gesture if you no longer know the password or the network moved.

---

## Things to try (demonstration)

### 1. Wake it up and say hello

Touch the pad once to wake the screen, then tap it slowly. The face cycles through all 24 expressions. Hold the pad for about 1.2 seconds: heart eyes, blush and a purr. Release and it returns to the previous face.

### 2. Set a morning alarm

1. B1-tap to **ALARM**.
2. Touch-tap the hour field until it reads the hour you want; touch-hold to move to minutes; touch-tap to set them.
3. Touch-hold again to select the day preset; touch-tap to cycle Every day → Weekdays → Weekends.
4. The slot switches itself on as soon as you change a field; **B1 hold** toggles it off or back on.
5. When it rings, tap **B1** to snooze 9 minutes, or hold **B1** for 0.7 s to stop it.

The alarm still rings with the buzzer muted or during quiet hours.

### 3. Run a focus session

1. Go to **FOCUS**. Tap the touch pad to start 25 minutes.
2. Tap again to pause; hold to reset.
3. After the work phase it switches to a 5-minute break automatically.
4. Every fourth completed session gives a 15-minute long break.
5. Open the web studio to see the last seven days as bars and the session count.

### 4. Use it as a kitchen timer

1. Go to **TIMER**. Tap the touch pad until the preset is 10 minutes.
2. Hold the touch pad to start.
3. Tap to pause; hold to reset. B2 hold adds a minute if the pasta needs longer.
4. At zero it flashes **TIME UP** and beeps.

### 5. Draw from your phone

1. Open `http://<device-ip>/`.
2. In **Draw**, pick a brush and draw. The preview is the actual 128×64 canvas.
3. Press **Upload image…** to turn a photo into a dithered black-and-white picture.
4. Choose a slot and press **Save here** to keep it.
5. On the device, go to **CANVAS**; tap the touch pad to cycle Draw → Text → animations.

### 6. Check the weather and the sky

Go to **WEATHER** for the current conditions and **FORECAST** for the next three days and the AQI. If you are somewhere else, open the web studio, type the city into **Weather location** and press **Search** — the device geocodes it and the header changes to that place. If rain is likely in the next three hours and rain alerts are on, the device shows a rain expression. At night the OLED dims earlier (20 s) because the API reports `is_day = false`, and the weather icon becomes a moon.

### 7. Find it under a pile of paper

Open the web studio and press **Find my device**. It beeps twice, shows a surprised face and jumps to the eyes page. (The alarm and the find beep are deliberately not silenced by quiet hours.)

### 8. Play a round

Go to the last page, **GAME**. Tap B1 to jump the cacti in the dinosaur runner — it starts slow and speeds up as your score climbs. Your best score is kept across reboots. Hold B1 for 1.5 s to leave.

### 9. B1-only tour (B2 not needed)

Everything below also works with B1 alone, without touching B2:

```
tap → CLOCK → ALARM → CALENDAR → STOPWATCH → TIMER → FOCUS → WI-FI
    → WEATHER → FORECAST → CANVAS → MOTION → SYSTEM → GAME → (wrap to EYES)
double-tap → back one page (second press within 0.6 s; a slow tap is fine)
triple-tap → settings (0.6 s between taps)
hold 1 s → back to eyes (settings from the eyes page)
hold 3 s → Wi-Fi portal
hold 10 s → forget Wi-Fi
```

---

## Troubleshooting

### Display

| Symptom | Check |
|---|---|
| Screen stays black | OLED on **3V3**, SDA on **4**, SCL on **5**, GND common. Try address `0x3D` (some modules). Run an I²C scanner. |
| Garbled pixels / random resets | Wires too long or loose; add GND returns, shorten SDA/SCL, keep 400 kHz or lower `I2C_CLOCK_HZ` to 100000. |
| Display works but dim | Brightness setting (settings menu or web slider); night auto-dim may be active. |
| Text wraps or spills | This firmware sets `setTextWrap(false)`; if you edit literals, keep them under 21 characters at size 1 and under 10 at size 2. |

### Motion

| Symptom | Check |
|---|---|
| `No IMU found` | `AD0` to GND, 3V3/GND, SDA/SCL. The firmware looks for `0x68`. |
| `MPU calibration failed` | Keep the device still on a flat surface; power-cycle and retry; check for a clone module with a shifted axis. |
| Eyes do not follow tilt | Motion page shows `NO SENSOR` or `READING...`; recalibrate with B2 hold, or check `mpuAvailable` on serial. |
| Constant heart eyes | The shake detector is firing. Recalibrate; the firmware measures the actual accel scale at boot to handle clone modules. |

### Buttons and touch

| Symptom | Check |
|---|---|
| B1 does nothing | GPIO21 (pad `TX`) to GND, other leg to the pad; internal pull-up. With CDC off, GPIO20/21 belong to UART — enable **USB CDC On Boot**. |
| B2 seems dead | Both buttons are wired on this build: check GPIO20 to GND on diagonally opposite legs, and **USB CDC On Boot** enabled. If B2 is stuck shut at boot (plunger pinched/glued tight or switch pre-loaded), the firmware blocks B2 and the chord after 3 s until it is seen released — use the B1 double/triple/hold shortcuts meanwhile; B2 re-arms on its first release. |
| Button hard to press / stuck down | With the glue-free stack this usually means the plunger flange is pinched in the Ø8.8 guide bore or the switch is not seated fully on the shoulder ring. Open the cover, lift the plunger out, trim any stringing from the bore and lid hole, and press the switch in until the body stops on the ring. A 160 gf 6×6 switch is noticeably lighter. The tap window is 0.6 s, so a slow double-tap still works, and the web studio's **Device** card changes pages with one click. |
| Touch always on | TTP223 A/B pads may be bridged; leave them unsoldered. Check that `I/O` is on GPIO10, not 3V3. |
| Touch never works | TTP223 needs 3V3 and a common ground; output is active HIGH. If using a bare pad, set `TOUCH_IS_CAPACITIVE_PAD` to `1`. |
| Button stuck at boot | The firmware detects a pin held LOW for 12 s and leaves setup mode. Check for a solder bridge or a shorted switch. |

### Sound

| Symptom | Check |
|---|---|
| No sound | Buzzer `I/O` on GPIO3, VCC 3V3, GND. Send `b` on serial to test. |
| Buzzer on all the time | Active-low vs active-high. Send `i` to invert, or change `buzzerActiveLow`. |
| Too quiet | Active buzzers are loud only at resonance; make sure the case hole is open. |
| No beep at night | Quiet hours (22:00–07:00) mute UI beeps; alarms and timers still sound. |

### Wi-Fi and time

| Symptom | Check |
|---|---|
| No hotspot visible | It is 2.4 GHz only. Hold B1 3 s; the AP name is `CuteDeskAssistant`. |
| Portal opens but scan is empty | Wait a few seconds and reload; scanning takes ~4 s. Type the SSID manually if needed. |
| Joins home but not phone hotspot | Save the hotspot from the portal with **Save & restart**, keep the phone awake, set the band to 2.4 GHz. |
| Wrong network after boot | The preferred entry is unreachable; it rotates through the list. Use **Connect now** on the right network. |
| `NO_AP_FOUND` for every network | Old firmware bug fixed in this build; if seen, update. The boot path now clears the stale SSID and wraps through all entries. |
| Clock wrong by hours | Timezone setting. Default is IST. Change in settings or web; it commits immediately. |
| Clock shows `NO TIME` | NTP needs internet. Connect Wi-Fi and wait; the clock is kept across resets once set. |
| Weather says `NO WEATHER` | No internet, API outage, or the hard-coded location is wrong. Check `WEATHER_LAT`/`WEATHER_LON`. |

### Upload and boot

| Symptom | Check |
|---|---|
| `partition 0 invalid magic number` boot loop | **Flash Mode = DIO**, not QIO. |
| Upload cannot connect | Hold BOOT, tap RST, release BOOT; lower upload speed; try another cable. |
| OTA upload fails | Use `min_spiffs` (or another OTA-capable scheme), upload a `.bin`, keep power stable. |
| Board reboots when the buzzer sounds | USB port or 3.3 V regulator sagging. Use a powered hub or a better cable; the buzzer is a pulsed load. |
| `Sketch too big` | Select `min_spiffs`; the app slot is 1.9 MB. |

---

## Serial commands and API

### Serial (115200)

| Key | Action |
|---|---|
| `b` | Buzzer test |
| `i` | Invert buzzer trigger polarity |
| `m` | Mute / unmute the buzzer |
| `s` | Silence the buzzer now |
| `l` | List saved Wi-Fi networks |
| `1`–`4` | Prefer saved network 1–4 and reboot into it |

### HTTP endpoints

| Endpoint | Purpose |
|---|---|
| `/` | Web studio |
| `/api/state` | Page, mode, brightness, expression (index, name, auto, interval), Wi-Fi IP, heap, timer/focus/stopwatch state |
| `/api/status` | Dashboard status: IP, RSSI, heap, uptime, chip °C, reset reason, firmware version, weather place |
| `/api/page?i=N` | Jump to page N (0–13) |
| `/api/expression?i=N`, `?auto=0/1`, `?int=SEC` | Pick a face, toggle Auto, set the interval (0–120 s) |
| `/api/weather?city=NAME` | Geocode a city, save it and reload the forecast |
| `/api/restart` | Reboot the device |
| `/api/fb` | Current 1-bit framebuffer |
| `/api/slot?i=N`, `/api/save?i=N`, `/api/load?i=N` | Canvas slots |
| `/api/draw`, `/api/mode`, `/api/text`, `/api/anim` | Canvas drawing, mode, text, animation |
| `/api/bright`, `/api/settings` | Brightness and settings sync |
| `/api/stopwatch`, `/api/timer`, `/api/focus` | Desk tools |
| `/api/alarm`, `/api/alarmstop`, `/api/quiet`, `/api/tz` | Alarms, quiet hours, timezone |
| `/api/calendar`, `/api/night`, `/api/rain` | Event countdown and display toggles |
| `/api/find` | Find my device |
| `/api/ota` | Firmware upload (POST) |
| `/wifi` | Wi-Fi portal |
| `/api/wifi/scan` | Scan; returns saved list, networks, channel, encryption, attempt status/reason |
| `/api/wifi/connect?i=N`, `/api/wifi/del?i=N` | Prefer / remove a saved network |
| `/api/wifi/save?ssid=…&pass=…` | Save and restart |
| `/api/wifi/forget` | Forget all networks |

---

## Specifications

| Item | Value |
|---|---|
| MCU | ESP32-C3, 32-bit RISC-V, 160 MHz, 4 MB flash, 400 KB SRAM |
| Wireless | Wi-Fi 802.11 b/g/n, 2.4 GHz; Bluetooth LE 5 |
| Display | SSD1306, 128×64, I²C, address `0x3C`, 400 kHz |
| Motion | MPU6050 / MPU6500, I²C `0x68`, polled at 25 Hz |
| Inputs | B1 GPIO21, B2 GPIO20, TTP223 GPIO10 |
| Output | Active buzzer on GPIO3 (active-low by default) |
| Power | 5 V micro-USB; 3.3 V logic (the reference case is USB only) |
| Enclosure | ESP32_Desk_Case_C3, 57.3 × 51.3 × 42.1 mm, PLA/PETG, 4 × M3 × 12 mm screws |
| Firmware | v4.10, ~1.43 MB flash (72 %), ~52 KB RAM (16 %) |
| Board | ESP32-C3 CORE, 21 × 51 mm, 2 × 16 castellated header |
| Pages | 14 |
| Expressions | 24, plus weather-driven faces and optional auto rotation (0–120 s) |
| Saved Wi-Fi networks | 4 |
| Alarm slots | 3, with snooze 9 min and a 1-minute auto-stop |
| Canvas slots | 4 × 1 KB |
| Weather | Open-Meteo current + 3-day forecast + European AQI; 15-minute refresh; city search |

---

## Customising

### Change the weather location

Open the web studio and use **Weather location** — type a city, press **Search**. The device geocodes it, saves the latitude, longitude and name, and refetches. Nothing needs reflashing. To change the fallback used by a fresh board (and by **Forget all**), edit `sketch_nov26a.ino`:

```cpp
const float WEATHER_LAT = 12.9716;
const float WEATHER_LON = 77.5946;
...
char weatherPlace[24] = "Bengaluru";
```

The place name is drawn at text size 1 in the WEATHER header, so about 20 characters fit.

### Change the timezone list

Edit `TZ_TABLE[]`:

```cpp
const TzEntry TZ_TABLE[] = {
  { "IST", "IST-5:30" },
  { "UTC", "UTC0" },
  ...
};
```

The second field is a POSIX TZ string with DST rules. Keep `tzIndex` in range; the settings menu cycles through the table.

### Change the face personality

The face is driven by tuning constants near the top of the sketch:

```cpp
const float SPRING_K = 220.0f;   // eye spring stiffness
const float SPRING_C = 24.0f;    // damping
const float TILT_TO_EYE_X = -0.52f;  // px per degree; negative on this build so the eyes follow the lean
const float TILT_TO_EYE_Y = 0.40f;
const unsigned long SLEEP_AFTER_MS = 60000UL;
const unsigned long DIM_AFTER_MS = 180000UL;
```

The expressions live in `expressionNames[]` and the `Expression` enum, and each one is drawn by its own function — `drawNormalFace()`, `drawHappyFace()`, … `drawHopefulFace()` — with `drawCurrentExpression()` as the switch. Adding a face means three edits: the enum value, the name string and a `case` in `drawCurrentExpression()`. `isAnimatedFace()` decides which faces redraw every 40 ms (use it for anything that moves). The eyes are squircle style A: 40×44 px, radius 12, with a glossy pupil and the little `w` cat mouth; `drawLidOverEye()` makes the half-closed looks (bored, smug, grumpy) without drawing a new eye. Keep `display.setTextWrap(false)` and keep every centred literal inside 128 px.

Auto rotation is `updateAutoExpression()`: it advances one face every `expressionIntervalSec` (0 = off) and only on the eyes page, never over a reaction or a blink. Weather still suggests a face through `weatherToExpression()` whenever the sky changes.

### Enable the battery gauge

1. Solder a 100k/100k divider from the cell positive to GPIO0 (ADC), with the midpoint at GPIO0.
2. Uncomment `#define ENABLE_BATTERY 1`.
3. The SYSTEM page chip changes from RSSI to `BAT nn%`.

Do not connect a Li-ion cell directly to 3V3. Use a proper charger/boost path and test it before closing the case. The reference **ESP32_Desk_Case_C3** enclosure is USB only and has no cell pocket, so a battery build needs a different case.

### Manual pictures

Every diagram and screen mockup used above is pre-rendered and stored in the `assets/` folder next to this manual, so nothing extra needs to be installed to read or print it. `manual.html` is the same text as one printable page (rebuild it with `python build_manual.py`); `../case_360/index.html` holds the 360° turntable, the base plate and the interior sections.

---

*Built for the ESP32-C3 CORE. Have fun, and keep the antenna clear.*
