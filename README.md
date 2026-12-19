# Cute Desk Assistant

![Assembled case: OLED window on the front, touch heart and buttons on top](manual/assets/case_iso.png)

A tiny ESP32-C3 desk companion in a 3D-printed case: an SSD1306 OLED face
that follows tilt, blinks, sleeps and reacts to touch — plus a clock, alarm,
calendar, stopwatch, timer, Pomodoro focus timer, weather, forecast, drawing
canvas, motion level, system info and a one-button game, all configurable
from the device or from the built-in web studio. No app, no cloud account.

This repo contains everything needed to build one from scratch: firmware,
printable case files, wiring diagrams and the full build manual.

## Features

- **14 pages** in order: EYES → CLOCK → ALARM → CALENDAR → STOPWATCH →
  TIMER → FOCUS → WI-FI → WEATHER → FORECAST → CANVAS → MOTION → SYSTEM → GAME
- **Expressive face:** 24 expressions, squircle eyes with glossy pupils that
  follow tilt (whole face leans with the look direction), blink, sleep,
  petting hearts, shake and tilt reactions, weather-driven expressions
- **Two-button + touch controls** (B1 alone is enough for everything — see
  [Controls](#controls))
- **Web studio** at the device IP (or `esp32-matrix.local`): live OLED
  preview, drawing canvas, face picker, all settings, status, and firmware
  OTA upload
- **Wi-Fi setup portal** with saved-network failover (up to 4 networks)
- **Buzzer** feedback, quiet hours, NTP time + weather from Open-Meteo

## Bill of materials

| Part | What to get | Qty | Notes |
| --- | --- | --- | --- |
| ESP32-C3 board | **CORE "contracted version", 21 × 51 mm, micro-USB**, 4 MB flash | 1 | Headers ship loose and are *not* needed — solder pigtails to the castellated pads, or fit headers on the component side only (see manual) |
| OLED | 0.96" SSD1306, 128×64, I²C, 4-pin | 1 | Usually address `0x3C` (some batches `0x3D`) |
| Motion sensor | MPU6050 GY-521 (or MPU6500), I²C | 1 | Tie `AD0` to GND → address `0x68` |
| Touch module | TTP223 digital module | 1 | Leave the A/B mode pads unsoldered (momentary) |
| Buttons | 6×6 mm momentary tactile switches | 2 | 6×6×5 as the case is generated; taller-stem type also works (see [case README](case/README.md)) |
| Buzzer | Active buzzer module, 3.3 V, 3-pin transistor type (8550) | 1 | Approx. 34 × 13 × 11.5 mm, active-low I/O |
| Screws | M3 × 12 mm countersunk (flat-head) self-tapping | 4 | Longer screws bottom out in the pilots |
| Power | Micro-USB **data** cable + 5 V supply | 1 | USB power only — the case has no battery |
| Sundries | Silicone wire (30 AWG is comfortable), solder, heat-shrink | — | |
| Tape | Thin double-sided tape / VHB | small piece | TTP223 mounting only — boards snap in without glue |
| Foam pad | Small piece of foam | optional | Behind the OLED to stop rattling |

**Tools:** Soldering iron (fine tip), flush cutters, M3 screwdriver,
multimeter (optional, for checking pads), and a 3D printer (PLA or PETG,
0.4 mm nozzle). The full parts/wiring manual is
[`manual/ESP32_Desk_Assistant_Manual.md`](manual/ESP32_Desk_Assistant_Manual.md).

## Wiring

![Wiring card](manual/assets/wiring.png)

| Signal | ESP32-C3 GPIO | CORE header pin | Goes to |
| --- | --- | --- | --- |
| I²C SDA | GPIO4 | 28 | OLED `SDA` + MPU6050 `SDA` |
| I²C SCL | GPIO5 | 27 | OLED `SCL` + MPU6050 `SCL` |
| Touch | GPIO10 | 21 | TTP223 `I/O` |
| B1 — forward/action | GPIO21 | 8 | One switch leg; other leg to GND |
| B2 — back | GPIO20 | 9 | One switch leg; other leg to GND |
| Buzzer | GPIO3 | 20 | Buzzer module `I/O` |
| 3.3 V | — | 13, 18, 26 | All module `VCC` |
| GND | — | 1, 7, 14, 17, 25, 32 | All module `GND` |

Every rail is 3.3 V logic — never 5 V. For the switches use **diagonally
opposite legs** (the two legs on one long side are internally joined).
**Trust the silk names over pin numbers** — silk varies between batches;
the [pinout card](manual/assets/pinout.png) shows the vendor numbering used
here. Header pins under the board would hold it off the case pocket floor,
so solder short pigtails to the pads (or fit headers component-side only).

## Case (3D printing)

Files are in [`case/stl/`](case/stl/):

| File | Print orientation |
| --- | --- |
| `cover_print.stl` | Top face on the bed (already flipped), no supports |
| `base.stl` | Flat, countersinks facing **up** |
| `buttons.stl` | Both plungers on one plate, flange on the bed, one job |

Suggested settings (PLA or PETG, 0.4 mm nozzle): 0.2 mm layers,
3 perimeters, 4 top/bottom layers, 15–20% gyroid infill. If your printer
bridges poorly, add a small support only under the OLED window.

Finished case: ≈57.2 × 51.2 × 42.0 mm outside, 54 × 48 × 42 mm inside.
The ESP32-C3 CORE snaps into the base cradle (micro-USB end at the right
wall), the MPU6050 into a second cradle behind it, the OLED slides into a
channel in the front wall, and the switches press-fit into towers in the
lid. Full dimensions, assembly order and the parametric CadQuery generator
(`case/esp32_desk_case_c3.py`, edit parameters then re-run) are in
[`case/README.md`](case/README.md); rendered views, sections and the 360°
turntable are in [`case_360/`](case_360/index.html) (open `index.html`
locally).

## Firmware

### Prerequisites

1. **Arduino IDE** with the **ESP32 core 3.x** (this build was tested with
   core **3.3.12**): add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
   in Preferences → Additional Boards Manager URLs, then install
   **esp32 by Espressif** via Boards Manager.
2. **Libraries:** install **Adafruit GFX Library** and **Adafruit SSD1306**
   via Library Manager (accept the Adafruit BusIO dependency).
   `WiFi`, `WebServer`, `ESPmDNS`, `Preferences`, `DNSServer`, `Update` and
   `Wire` ship with the ESP32 core.

### Board settings

Open [`firmware/cute_esp32_assistant_v4/cute_esp32_assistant_v4.ino`](firmware/cute_esp32_assistant_v4/cute_esp32_assistant_v4.ino)
(`matrix_ui.h` must stay in the same folder), then set:

| Setting | Value |
| --- | --- |
| Board | **ESP32C3 Dev Module** |
| USB CDC On Boot | **Enabled** (required — B1/B2 sit on the UART0 pins GPIO20/21) |
| CPU Frequency | 160 MHz |
| Flash Size | **4 MB** |
| Flash Mode | **DIO** (required — a QIO bootloader reboot-loops on most C3 CORE boards) |
| Flash Frequency | 80 MHz |
| Partition Scheme | **Minimal SPIFFS (1.9 MB APP / 190 KB SPIFFS)** for OTA, or Huge APP (3 MB, no OTA) for USB-only flashing |

Select the board's USB port and upload. No Wi-Fi credentials are compiled
in — networks are saved from the setup portal (below), so a fresh flash
starts in setup mode.

### First boot & Wi-Fi setup

1. Power the device over micro-USB. Keep it still for a few seconds while
   it calibrates (`Calibrating / Keep still...`).
2. Hold **B1 for 3 seconds** — the WI-FI page shows `SETUP PORTAL`, the AP
   name `CuteDeskAssistant` and its password (`cute-` + last 4 hex digits
   of the chip MAC).
3. Join that access point, open `http://192.168.4.1`, pick your network,
   enter its password and press **Save & restart**. (Save/connect/remove/
   forget ask for the web admin login — username `admin`, password is
   `WEB_PASS` in the sketch, default `admin`: **change it**.)
4. The device restarts, joins the network, and the portal switches itself
   off 5 minutes after connecting. Open the IP shown on the WI-FI page (or
   `http://esp32-matrix.local/`) for the web studio.

## Controls

| Input | Gesture | Action |
| --- | --- | --- |
| B1 (right) | Tap / double-tap / triple-tap | Next page / previous page / settings menu |
| B1 | Hold 1 s / 3 s / 10 s | Eyes page (settings from EYES) / Wi-Fi portal / forget all networks + reboot |
| B2 (left) | Tap / double-tap / hold | Previous page / eyes ↔ last page (next alarm slot on ALARM) / context action (lap, +1 min, skip focus, refresh, …) |
| B1 + B2 | Hold together | Settings menu |
| Touch heart | Tap / hold | Cycle expressions, petting, and per-page actions (see manual) |

## Web studio

Open `http://<device-ip>/` from the same network: live OLED preview,
drawing canvas (pushes to the CANVAS page), 24-face picker, alarm/quiet/
timezone/calendar settings, device status, restart, and OTA firmware
upload (`.bin` built with an OTA-capable partition scheme). Restart, OTA
and all Wi-Fi changes require the admin login above; everything else is
open on your LAN.

## Repository layout

```
README.md
firmware/
  cute_esp32_assistant_v4/         Arduino sketch (firmware v4.10)
case/
  stl/                             Printable case files (cover, base, plungers)
  esp32_desk_case_c3.py            Parametric case generator (CadQuery)
  README.md                        Dimensions, print settings, assembly
manual/
  ESP32_Desk_Assistant_Manual.md   Full build & user manual
  manual.html                      Same manual as one printable page
  assets/                          Wiring, pinout, case and UI diagrams
case_360/
  index.html                       Turntable, base plate, sections, button stack
build_manual.py                    Markdown -> manual/manual.html
case_iso.py                        Renders manual/assets/case_iso.png
manual_assets.py                   Renders the pinout/wiring cards
sync_firmware.py                   Mirrors the sketch to the delivery folder
```

## Documentation & troubleshooting

The [manual](manual/ESP32_Desk_Assistant_Manual.md) is the source of truth:
pin-by-pin wiring with reasoning, assembly order, flashing recovery
(hold BOOT while plugging in), every page's gestures, web-studio tour,
serial commands and a troubleshooting table (motion not following, buttons
dead, OLED at `0x3D`, no time yet, OTA failures, …).

## License

No license file yet — all rights reserved by the author for now. If you
build one, opening an issue/PR with photos and corrections is very welcome.
