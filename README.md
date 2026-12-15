# Cute Desk Assistant

A tiny ESP32-C3 desk companion: an SSD1306 OLED face that follows tilt, blinks, sleeps and reacts to touch, plus a clock, alarm, calendar, stopwatch, timer, Pomodoro focus timer, weather display, drawing canvas and a one-button game.

Everything is configured on the device or from the built-in web studio. No app, no cloud account.

## Build it

Start with the manual:

**[manual/ESP32_Desk_Assistant_Manual.md](manual/ESP32_Desk_Assistant_Manual.md)**

It covers, in order:

1. What you need (parts list)
2. Wiring — pin-by-pin for the ESP32-C3 CORE (21 × 51 mm, micro-USB)
3. Assembly and the 3D-printed enclosure
4. Software setup and flashing
5. First boot, controls and the fourteen pages
6. Web studio and Wi-Fi setup
7. Troubleshooting, serial commands and specifications

The same text is available as a self-contained web page: `manual/manual.html`
(rebuild with `python build_manual.py`).

## Repository layout

```
README.md
firmware/
  cute_esp32_assistant_v4/         Arduino sketch (firmware v4.9): open this
                                   folder in the Arduino IDE and compile for
                                   esp32:esp32:esp32c3 (USB CDC on boot,
                                   min_spiffs partitions, DIO flash)
build_manual.py                    Markdown -> manual/manual.html
case_iso.py                        renders manual/assets/case_iso.png
manual_assets.py                   renders the pinout/wiring cards
sync_firmware.py                   mirrors the sketch and rebuilds COMPLETE_CODE.txt
manual/
  ESP32_Desk_Assistant_Manual.md   the full build and user manual
  manual.html                      the manual as one printable page
  assets/                          wiring, pinout, case and UI diagrams used by the manual
case_360/
  index.html                       turntable, base plate, sections and button stack
.gitignore
```

## Hardware at a glance

| Part | Notes |
|---|---|
| ESP32-C3 CORE, 21 × 51 mm | micro-USB, 4 MB flash, `esp32:esp32:esp32c3` |
| SSD1306 OLED 128x64 | I2C, address `0x3C` (some batches `0x3D`) |
| MPU6050 / MPU6500 | GY-521 breakout, address `0x68` |
| TTP223 touch module | active HIGH; a bare capacitive pad also works |
| 2x 6x6 mm tactile buttons | both wired (B1 alone also works via double/triple-tap) |
| Active buzzer module | 3.3 V, active-low |
