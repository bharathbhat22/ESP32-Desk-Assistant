/*
  ===========================================================
   CUTE DESK ASSISTANT  -  ESP32-C3, canvas web UI
  ===========================================================
   Hardware: ESP32-C3 CORE, 21 x 51 mm, micro-USB
             + SSD1306 128x64 OLED + MPU6050/6500
             + touch sensor module (GPIO10) + push button (GPIO21 -> GND)
             + second push button (GPIO20 -> GND) + active buzzer (GPIO3)
   Both buttons are the taller 6x6 tactile type (longer stem) with the
   case plungers glued straight onto the stems; electrically they are the
   same momentary switches to GND as before (pressed = LOW).

   Board: ESP32-C3 CORE ("contracted version"), 4 MB flash. Compile with
   "esp32:esp32:esp32c3". Use PartitionScheme=min_spiffs (1.9 MB per
   slot) to keep the web OTA upload working; huge_app also fits but has
   no OTA slot, so that build is USB-flash only.
   Set USB CDC On Boot = Enabled (CDCOnBoot=cdc): the two buttons sit on
   GPIO20/21, which are the hardware UART pins. With USB CDC on, Serial
   uses the USB port and leaves GPIO20/21 free.
   Set Flash Mode = DIO (FlashMode=dio). The core defaults to QIO, but
   most C3 boards carry DIO-only flash; a QIO bootloader cannot
   read the partition table and the board reboot-loops with
   "partition 0 invalid magic number". DIO at 80 MHz is fine.

   CONTROLS (two-button build):
     B1 tap ............ next page (0.6 s multi-tap window, beeps on release)
     B1 double-tap ..... previous page (second tap within 0.6 s)
     B1 triple-tap ..... settings menu (0.6 s between taps)
     B1 hold 1 s ....... eyes page; on the eyes page it opens settings
     B1 hold 3 s ....... Wi-Fi setup portal
     B1 hold 10 s ...... forget Wi-Fi and reboot
     B2 tap ............ previous page
     B2 double-tap ..... eyes <-> last info page
     B2 hold ........... context action (lap, +1 min, skip focus,
                          refresh weather, reconnect Wi-Fi, etc.)
     B1 + B2 hold ...... settings menu (brightness, 12/24 h, buzzer,
                          quiet hours, timezone, exit)
     Touch ............. expressions + stopwatch/timer/focus/alarm controls

   NOTE: both buttons are fitted and working on this build. B1's double- and
   triple-tap shortcuts are kept as a redundant alternative to B2/chord, so
   every page and the settings menu stay reachable either way. The one
   exception is a B2 found stuck LOW at boot (glued plunger held shut,
   solder bridge): the chord stays blocked until B2 is seen released.

   ALARM page (after CLOCK): three slots
     tap ............... +1 on the selected field (hour/minute/days)
     hold .............. switch field (hour -> minute -> days)
     B1 hold ........... alarm on/off
     B2 hold ........... alarm on/off
     B2 double-tap ..... next slot
     B2 press (ringing)  stop the ringing alarm
     B1 tap / touch .... snooze 9 min while ringing
     B1 hold (ringing) . stop the alarm for good

   CALENDAR page (after ALARM):
     tap ............... next month
     hold .............. jump back to the current month
     B2 hold ........... previous month
     header ............ optional event countdown set from the web UI

   QUIET HOURS: 22:00-07:00 by default. UI beeps go silent, the alarm
   clock still rings. Toggle in the settings menu.

   New in v4.10:
     * The Flappy mini-game is replaced by a Dinosaur runner: tap to
       jump the cacti, animated run cycle, scrolling ground and drifting
       clouds. Difficulty ramps with score - speed rises 95 -> 305 px/s,
       spawn gaps tighten, and double cactus clusters appear past 25 pts
       (triples past 80), while the first obstacle is delayed so the
       opening points are easy. Controls are unchanged (B1/touch = jump,
       B2 tap = pause, B2 double/hold = restart, hold 1.5 s = leave) and
       the best score is still kept in flash

   New in v4.9:
     * Security hardening of the web UI: the Wi-Fi credentials are no
       longer hardcoded (blank by default; networks are saved from the
       setup portal), the restart / OTA / Wi-Fi-change routes require
       HTTP Basic auth (admin / WEB_PASS) and are POST-only, an aborted
       OTA upload now aborts Update cleanly instead of wedging future
       updates until reboot, and numeric web inputs (alarm, quiet
       hours, timer, focus) are range-clamped before use so negative
       values cannot wrap into huge unsigned ones
     * A missing OLED no longer halts the boot: the device keeps
       running headless (buzzer, alarm, web UI) with display flushes
       skipped

   New in v4.8:
     * Whole-face lean: the entire face (eyes, brows, mouth, cheeks,
       crown, sunglasses) now leans up to 6 px toward the tilt / the
       side the eyes are looking, on top of the pupils' own travel, so
       the head turns as well as glancing. Accessories (sparkles,
       sweat drops, floating hearts, "Z"s, "?") stay put for depth;
       crying tears follow the eyes they fall from

   New in v4.7:
     * Eye tilt direction fixed on this build: TILT_TO_EYE_X is now
       negative, so tilting the device left moves the eyes left (and
       right moves them right) instead of the opposite way. The MOTION
       page bubble/numeric roll are raw sensor values and are unchanged
     * Tilt sensitivity raised about 25% (eye X 0.42 -> 0.52 px/deg,
       eye Y 0.32 -> 0.40 px/deg); tilts inside the 1.5 deg deadband
       are still ignored

   New in v4.6:
     * Two-button build: both buttons replaced with the taller 6x6 tactile
       type (longer stems, case plungers glued directly to the stems) and
       B2 (GPIO20) is now wired and working, so the B1-only/open-circuit
       assumption is gone. B2 tap/double-tap/hold and the B1+B2 chord are
       first-class controls; B1 double/triple-tap remain as shortcuts
     * A B2 that reads stuck LOW at boot now re-arms as soon as it is seen
       released, instead of losing the B1+B2 chord until the next reboot
       (the stuck-switch guard itself is unchanged, and that first release
       no longer counts as a tap)

   New in v4.3:
     * 24 expressions (13 new: bored, excited, suspicious, dizzy, shy,
       smug, anxious, relieved, proud, curious, playful, grumpy, hopeful)
       in the same squircle style, with the "w" cat mouth
     * Web face picker with Auto mode and an interval (0 = weather only)
     * WEATHER header shows the searched city; the web studio geocodes
       and saves it (no reflash, survives reboots)
     * FORECAST page is now three day rows (weekday, icon, H/L, rain %)
     * Dashboard: page switcher, /api/status (IP, RSSI, heap, uptime,
       chip degC, reset reason, version), restart, refresh weather
     * SYSTEM page shows the on-die chip temperature
     * Radio power save is turned off and the server closes each socket
       promptly. USB-CDC logging no longer blocks loop() for seconds when
       no serial monitor is open, so the preview and APIs stay responsive
     * Web studio: the alarm rows now load and save their real values
       (they were built with reversed arguments)

   New in v4.5:
     * Renamed to Cute Desk Assistant: the boot banner, the splash screen
       (CUTE DESK / ASSISTANT) and the setup portal no longer carry the old
       "ESP32 Desktop Assistant v4" / "Cute Assistant" wording. The setup
       hotspot is now CuteDeskAssistant
     * B1 page changes act on release, not after the multi-tap window. A tap
       changes the page immediately; a second tap inside 0.6 s snaps back one
       page (so "back" still works on a stiff switch), a third opens settings
     * Page wipe is 150 ms (was 250 ms), and the double-tap correction snaps
       instead of wiping twice

   New in v4.4:
     * Button comfort for stiff or glued switches: the B1 multi-tap window is
       0.6 s (was 0.22 s), so a slow double-tap still goes back, and every
       click beeps on release instead of after the window closes
     * A B2 that is stuck LOW (glued plunger, solder bridge) is ignored 3 s
       after boot: it can no longer turn a B1 hold into the B1 + B2 chord.
       Every page and the settings menu stay reachable from B1 alone
     * Touch: a TTP223 that powers up HIGH no longer counts as a tap, so the
       chosen face and the Auto setting survive a reboot

   New in v4.2:
     * Faster screen updates: only changed 8-pixel pages are sent over
       I2C, so the eyes run at 50 fps instead of ~23 ms per full frame
     * Three alarm slots with day presets, snooze and a louder repeat
     * POSIX timezone table (IST/UTC/LON/BER/NYC/LAX/SYD/TOK) with
       automatic DST, plus a daily NTP re-sync
     * Weather: is_day, rain-in-the-next-3-hours alert, night auto-dim
     * Weather JSON is parsed in place (no String allocations)
     * Focus: long break every 4th session + 7-day history bars
     * Web UI: alarm, quiet hours, timezone, calendar event, night/rain
       toggles, find-my-device and OTA firmware upload
     * Flash writes are debounced (one commit per burst of changes)
     * IMU polled at 25 Hz, Wi-Fi TX power trimmed to 8.5 dBm
     * Optional battery gauge (compile flag ENABLE_BATTERY)

   New in v4 (see matrix_ui.h):
     * CANVAS page: the WHOLE 128x64 OLED is a canvas (no 8x8 grid)
     * Web UI (phone/PC browser): live copy of the OLED, draw with
       pen/line/rect/circle/fill, load images, big scrolling text,
       7 full-resolution animations, 4 save slots in flash,
       brightness slider. The 8x8 "LED matrix" look is now only a
       preview style in the web page.
     * Touch on the CANVAS page cycles Draw / Text / animations
     * OLED brightness setting is now remembered and respected
       by the power-saving wake-up

   New in v4.1:
     * STOPWATCH page: tap the touch sensor to start/stop, hold it
       to reset
     * TIMER page: tap cycles the preset (1/3/5/10/15/30/60 min),
       hold starts; while running tap pauses, hold resets; the page
       flashes TIME UP when the countdown ends
     * Web UI: stopwatch and timer controls in a "Desk tools" card

   Fixes in v3.1 (compared to your v3):
     * TOUCH FIX: v3 used touchRead(), which only works on a bare
       touch pad. A touch MODULE (TTP223 etc.) has a digital output,
       so it is read with digitalRead() again. A switch
       (TOUCH_IS_CAPACITIVE_PAD) lets you pick either type.
     * pinMode(TOUCH_PIN) and the initial touch/button states are
       set up again in setup()
     * Touch: cycles from the pending face, cancels reactions,
       first touch on a sleeping device only wakes it, returns
       to the eyes page
     * Weather expressions are no longer blocked for the first
       60 s after boot, and come back after waking from sleep
     * Auto-sleep only starts when the eyes can really fall asleep
     * Weather task stack restored to 12 KB (TLS needs it)
     * display.begin() no longer re-initialises I2C on default pins
     * calibrateMPU() failure disables motion again (v3 ignored it)
     * delay(1) restored in loop(); M_PI replaced by a constant
     * WiFi credentials are left empty - fill in your own

   v3 additions (from v2):
     * 5 new expressions: Wink, Confused, Crying, Cool, Starstruck
     * Weather-reactive eyes (auto-picks expression from weather)
     * Animated page transitions (vertical wipe reveal)
     * Star-pupil and teardrop draw helpers
     * User touch overrides weather expression for 60 seconds

   v2 additions (from v1):
     * Spring-physics eye movement, eased blinks, double blinks
     * Expression changes happen "behind a blink"
     * Animated faces: floating Zzz, pulsing hearts, petting hearts
     * Weather runs in its own FreeRTOS task (no more freezes)
     * Burst IMU read, 400 kHz I2C, wrap-safe angle filter
     * No String objects in the draw path
     * Millis()-rollover-safe timers
     * Auto sleep and OLED dimming when idle
  ===========================================================
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <esp_system.h>
#include <esp_wifi.h>   // esp_wifi_get_ps(): report the radio power-save mode

// =====================================================
// HARDWARE
// =====================================================

// Bumped whenever the visible feature set changes. Shown in /api/status and
// on the web dashboard so it is obvious which build the device is running.
#define FW_VERSION "4.10"

// Web admin password for the sensitive routes in matrix_ui.h (restart,
// OTA upload, Wi-Fi save/connect/delete/forget); the username is
// "admin". Change this and reflash to change the password - there is
// no in-browser way to reset it, USB flashing is the recovery path.
#define WEB_PASS "admin"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

// ----- ESP32-C3 CORE pin map (21 x 51 mm, micro-USB) -----
// Header numbers: 1-16 down one long edge, 17-32 down the other.
// Strapping pins GPIO2/8/9 and the USB pins GPIO18/19 are left alone.
#define SDA_PIN 4
#define SCL_PIN 5

#define TOUCH_PIN 10            // TTP223 digital output (HIGH while touched)
#define BUTTON_PIN 21           // forward button: pin 8 "UART0_TX" -> GND, active LOW
#define BUTTON2_PIN 20          // backward button: pin 9 "UART0_RX" -> GND, active LOW
#define BUZZER_PIN 3            // active buzzer module I/O (module VCC -> 3V3)
bool buzzerActiveLow = true;    // 8550 PNP modules: LOW = sound, HIGH = silence
bool buzzerEnabled = true;      // master mute, saved in the "focus" prefs

// What kind of touch sensor is on TOUCH_PIN?
//   0 = touch MODULE with a digital output (TTP223 and similar):
//       the pin goes HIGH while touched  -> digitalRead()
//   1 = bare pad / wire using the ESP32's built-in capacitive
//       sensing                          -> touchRead()
#define TOUCH_IS_CAPACITIVE_PAD 0
const int TOUCH_PAD_THRESHOLD = 40;   // only used when the switch above is 1

#define MPU_ADDR 0x68

// ----- optional battery gauge -----
// The C3 has no GPIO34, so this is off and the case has no battery bay.
// If you ever add one, use a free ADC1 pin (0-4) and fix the defines below.
// #define ENABLE_BATTERY 1
#ifdef ENABLE_BATTERY
  #define BATTERY_ADC_PIN 0
  #define BATTERY_DIVIDER 2.0f     // 100k/100k -> half the pack voltage
#endif

// 400 kHz is the SSD1306 standard maximum. Once everything works you
// can try 800000UL or 1000000UL for even higher frame rates (most
// modules tolerate it, but it is out of spec, so test it).
#define I2C_CLOCK_HZ 400000UL

const float RAD_TO_DEG_F = 57.2957795f;
const float PI_F = 3.14159265f;
const float GRAVITY = 9.80665f;

// Sensitivities that match the register settings in configureMPU()
const float GYRO_SENS = 65.5f;     // LSB per deg/s at +/-500 dps
const float ACCEL_SENS = 4096.0f;  // LSB per g at +/-8 g

// Last two arguments: I2C clock used while sending a frame / after it.
// Keeping both at 400 kHz avoids clock switching every frame.
Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET,
  I2C_CLOCK_HZ, I2C_CLOCK_HZ
);

// ----- fast display flush -----
// Adafruit's display() sends all 8 pages every time: 1024 bytes at
// 400 kHz is ~23 ms. We keep a shadow of what the panel already has
// and only send pages that actually changed. An eye frame usually
// touches 3-4 pages, and a wipe transition often touches one page
// per frame, so this is a 2-8x cut in bus time.
static uint8_t oledShadow[SCREEN_WIDTH * SCREEN_HEIGHT / 8];
static bool oledShadowValid = false;
static bool oledPresent = true;   // false after a failed begin(): flush() becomes a no-op

// A wipe transition used to re-run the whole page draw ~10 times.
// We capture the clean page once and replay it from this snapshot.
static uint8_t transitionSnapshot[SCREEN_WIDTH * SCREEN_HEIGHT / 8];
static bool transitionSnapshotValid = false;

// Timing shown on the SYSTEM page and printed once a second.
volatile unsigned long renderTimeUs = 0;
volatile unsigned long flushTimeUs = 0;
volatile unsigned long loopAvgUs = 0;
volatile unsigned long loopMaxUs = 0;

// displayFlush() / oledCommand() are defined further down, after the
// type declarations, so the Arduino prototype generator stays happy.

// =====================================================
// WIFI / WEATHER SETTINGS
// =====================================================

// Intentionally blank: networks are saved from the setup portal into
// flash (NVS). Fill these in locally only as a first-boot seed on a
// fresh device, and never share a build containing them.
const char* WIFI_SSID = "";
const char* WIFI_PASSWORD = "";

const char* WEATHER_LOCATION = "Bengaluru";
const float WEATHER_LAT = 12.9716;
const float WEATHER_LON = 77.5946;

// Runtime location, changed from the web studio and stored in NVS. The
// constants above are only the factory defaults.
float weatherLat = WEATHER_LAT;
float weatherLon = WEATHER_LON;
char weatherPlace[24] = "Bengaluru";

const unsigned long WEATHER_REFRESH_MS = 15UL * 60UL * 1000UL;
const unsigned long WEATHER_RETRY_MS = 30000UL;

// ----- time zones -----
// POSIX TZ strings handle DST automatically, so an alarm clock stays
// correct after the clocks change.
struct TzEntry {
  const char* label;
  const char* posix;
};

const TzEntry TZ_TABLE[] = {
  { "IST", "IST-5:30" },
  { "UTC", "UTC0" },
  { "LON", "GMT0BST,M3.5.0/1,M10.5.0" },
  { "BER", "CET-1CEST,M3.5.0,M10.5.0/3" },
  { "NYC", "EST5EDT,M3.2.0,M11.1.0" },
  { "LAX", "PST8PDT,M3.2.0,M11.1.0" },
  { "SYD", "AEST-10AEDT,M10.1.0,M4.1.0/3" },
  { "TOK", "JST-9" },
};

const uint8_t TZ_COUNT = sizeof(TZ_TABLE) / sizeof(TZ_TABLE[0]);
uint8_t tzIndex = 0;

// =====================================================
// TUNING KNOBS (change these to change the "personality")
// =====================================================

// Eye spring physics. Critical damping would be 2*sqrt(K) ~ 29.7.
// Lower damping = bouncier eyes, higher = slower and calmer.
const float SPRING_K = 220.0f;
const float SPRING_C = 24.0f;

// Tilt (degrees) -> eye offset (pixels). Use a negative number to
// flip a direction if the eyes look the wrong way on your build.
// X is negative on this build: with the MPU mounted X-arrow to the
// front, tilting the device left gave a positive tiltRoll and the
// eyes moved right, so the sign is flipped to follow the lean.
// Gains raised ~25% in v4.7 (X saturates its +/-11 px clamp at
// ~23 deg of tilt, Y its +/-7 px clamp at ~19 deg).
const float TILT_TO_EYE_X = -0.52f;
const float TILT_TO_EYE_Y = 0.40f;

const unsigned long EYE_FRAME_MS = 20;       // min time between frames
const unsigned long ANIMATED_FRAME_MS = 40;  // for spinning/pulsing faces

const unsigned long BLINK_CLOSE_MS = 70;
const unsigned long BLINK_OPEN_MS = 120;

const unsigned long SLEEP_AFTER_MS = 60000UL;   // sleepy eyes
const unsigned long DIM_AFTER_MS = 180000UL;    // dim the OLED

// =====================================================
// ENUMS
// =====================================================

enum ScreenPage {
  EYES_PAGE, CLOCK_PAGE, ALARM_PAGE, CALENDAR_PAGE, STOPWATCH_PAGE, TIMER_PAGE,
  FOCUS_PAGE, WIFI_PAGE, WEATHER_PAGE, FORECAST_PAGE, MATRIX_PAGE, MOTION_PAGE,
  SYSTEM_PAGE,
  GAME_PAGE,                 // the game is deliberately the last page
  PAGE_COUNT
};

const char* pageNames[] = {
  "EYES", "CLOCK", "ALARM", "CALENDAR", "STOPWATCH", "TIMER", "FOCUS",
  "WI-FI", "WEATHER", "FORECAST", "CANVAS", "MOTION", "SYSTEM",
  "GAME"
};

enum Expression {
  NORMAL_EYES, HAPPY_EYES, ANGRY_EYES, SURPRISED_EYES, SLEEPY_EYES, LOVE_EYES,
  WINK_EYES, CONFUSED_EYES, CRYING_EYES, COOL_EYES, STARSTRUCK_EYES,

  // Second batch. All of these follow the same squircle-eye + "w" cat
  // mouth style as the original faces.
  BORED_EYES, EXCITED_EYES, SUSPICIOUS_EYES, DIZZY_EYES, SHY_EYES,
  SMUG_EYES, ANXIOUS_EYES, RELIEVED_EYES, PROUD_EYES, CURIOUS_EYES,
  PLAYFUL_EYES, GRUMPY_EYES, HOPEFUL_EYES,

  EXPRESSION_COUNT
};

const char* expressionNames[] = {
  "Normal", "Happy", "Angry", "Surprised", "Sleepy", "Love",
  "Wink", "Confused", "Crying", "Cool", "Starstruck",
  "Bored", "Excited", "Suspicious", "Dizzy", "Shy", "Smug", "Anxious",
  "Relieved", "Proud", "Curious", "Playful", "Grumpy", "Hopeful"
};

// Catches "added an enum value but forgot the name" at compile time.
static_assert(sizeof(pageNames) / sizeof(pageNames[0]) == (size_t)PAGE_COUNT,
              "pageNames[] must match ScreenPage");
static_assert(sizeof(expressionNames) / sizeof(expressionNames[0]) == (size_t)EXPRESSION_COUNT,
              "expressionNames[] must match Expression");

enum MotionReaction {
  NO_REACTION, CURIOUS_REACTION, EXCITED_REACTION, PETTED_REACTION
};

enum BlinkState { BLINK_IDLE, BLINK_CLOSING, BLINK_OPENING };

// =====================================================
// GLOBAL STATE
// =====================================================

ScreenPage currentPage = EYES_PAGE;
ScreenPage lastInfoPage = CLOCK_PAGE;   // used by B2 double-tap
bool clock24h = true;                   // persisted in the "focus" prefs namespace

Expression currentExpression = NORMAL_EYES;
Expression pendingExpression = NORMAL_EYES;
bool expressionChangePending = false;

MotionReaction currentReaction = NO_REACTION;
unsigned long reactionUntil = 0;
bool tiltReactionLatched = false;

// ----- petting (touch held > 2 s) -----
Expression prePetExpression = NORMAL_EYES;
bool pettingActive = false;
unsigned long lastPurrAt = 0;

// ----- eye animation -----
float eyeX = 0, eyeY = 0;          // current eye offset (pixels)
float eyeVelX = 0, eyeVelY = 0;    // spring velocity
float targetEyeX = 0, targetEyeY = 0;

// Whole-face lean (pixels), recomputed in drawCurrentExpression() from the
// eye spring position and applied by the face helpers. The whole face
// (eyes, brows, mouth, cheeks) leans toward the tilt while accessories
// (sparkles, sweat drops, floating hearts, "Z"s, "?") stay put.
int faceLeanX = 0, faceLeanY = 0;

float lidOpen = 1.0f;              // 1 = open, 0 = closed
BlinkState blinkState = BLINK_IDLE;
unsigned long blinkStateStart = 0;
unsigned long nextBlinkAt = 0;
bool doubleBlinkPending = false;

unsigned long nextIdleLook = 0;
unsigned long idleLookUntil = 0;
float idleLookX = 0, idleLookY = 0;

float animTime = 0;                // seconds, wraps every 60 s
unsigned long lastAnimMicros = 0;
unsigned long lastEyeFrame = 0;
bool eyesDirty = true;
int drawnKx = 9999, drawnKy = 9999, drawnKl = 9999;

// ----- inputs -----
const unsigned long DEBOUNCE_MS = 40;
const unsigned long LONG_PRESS_MS = 1000;
const unsigned long TOUCH_HOLD_MS = 650;   // stopwatch/timer: hold = reset (or start)
const unsigned long PET_HOLD_MS = 1200;    // eyes page: hold this long = petting

bool lastTouchRaw = false;
bool stableTouch = false;
bool touchPressSeen = false;   // a release with no press edge is a boot glitch
unsigned long touchChangedAt = 0;
unsigned long touchDownAt = 0;
bool touchHoldHandled = false;
bool touchSuppressed = false;

bool lastButtonRaw = HIGH;
bool stableButton = HIGH;
unsigned long buttonChangedAt = 0;
unsigned long buttonDownAt = 0;
bool longPressHandled = false;
bool wokeScreenOnPress = false;

// A button wired straight to GND - or a tact switch whose two wires landed on
// the same side of the body - reads LOW for ever. No hold gesture may act on
// the pin until it has been seen HIGH at least once, otherwise a stuck button
// would reboot the board every 10 s and wipe the saved networks each time.
bool buttonArmed = false;
unsigned long bootAt = 0;

// ----- second button (GPIO20) -----
const unsigned long B2_DEBOUNCE_MS = 40;
const unsigned long B2_DOUBLE_MS = 250;      // double-tap window
const unsigned long B2_HOLD_MS = 700;        // context action
const unsigned long CHORD_HOLD_MS = 450;     // B1+B2 = settings

// ----- B1 multi-tap shortcuts (kept alongside the fitted B2) -----
// The forward button also covers backward navigation on its own:
//   1 tap  = next page
//   2 taps = previous page
//   3 taps = settings menu
// A tap acts on release straight away; a second tap inside this window
// corrects the move (see b1TapAction). 600 ms is deliberately forgiving: a
// stiff case button or a glued plunger often needs 300-400 ms between
// clicks, and the old 220 ms window made "back" impossible.
const unsigned long B1_MULTI_TAP_MS = 600;
uint8_t b1TapCount = 0;
unsigned long b1TapAt = 0;
ScreenPage b1BurstPage = EYES_PAGE;  // page when the current tap burst started

// While the alarm rings the forward button snoozes on a tap and stops the
// alarm for good when held; a B2 press stops it immediately (handleButton2).
const unsigned long ALARM_STOP_HOLD_MS = 700;
bool alarmButtonActive = false;
bool alarmStopHandled = false;

bool lastButton2Raw = HIGH;
bool stableButton2 = HIGH;
bool button2EverHigh = false;   // seen a real release at least once
bool button2Ignored = false;    // stuck LOW at boot -> chord blocked until released
unsigned long button2ChangedAt = 0;
unsigned long button2DownAt = 0;
bool button2HoldHandled = false;
bool button2Suppress = false;
bool button2WokeScreen = false;
bool button2TapPending = false;
bool button2DoubleCandidate = false;
unsigned long button2TapAt = 0;
unsigned long chordDownAt = 0;
bool chordHandled = false;

// ----- on-device settings overlay -----
bool menuActive = false;
bool menuDirty = false;
uint8_t menuIndex = 0;
unsigned long menuB1DownAt = 0;
bool menuB1Handled = false;

// ----- power saving -----
unsigned long lastActivity = 0;
bool autoSleeping = false;
bool displayDimmed = false;
bool displayBlanked = false;      // contrast is 0, so redraws are invisible
bool nightDimActive = false;      // weather says it is dark outside

// ----- IMU -----
#define MPU_WHO_AM_I       0x75
#define MPU_PWR_MGMT_1     0x6B
#define MPU_SMPLRT_DIV     0x19
#define MPU_CONFIG         0x1A
#define MPU_GYRO_CONFIG    0x1B
#define MPU_ACCEL_CONFIG   0x1C
#define MPU_ACCEL_XOUT_H   0x3B   // 14 bytes from here: accel, temp, gyro

bool mpuAvailable = false;
bool motionValid = false;
uint8_t imuIdentity = 0;
const char* imuName = "Unknown";

int16_t rawAX = 0, rawAY = 0, rawAZ = 0;
int16_t rawGX = 0, rawGY = 0, rawGZ = 0;
int16_t rawTemperature = 0;

float accelX = 0, accelY = 0, accelZ = 0;
float gyroX = 0, gyroY = 0, gyroZ = 0;
float sensorTemperature = 0;

// Measured at boot while the device lies still. Some MPU6500 modules ignore
// the ACCEL_CONFIG range bits and keep reporting +/-2 g data (16384 LSB/g)
// even though we ask for +/-8 g. Decoding those with the nominal 4096 LSB/g
// makes gravity look like ~3.8 g, which keeps the shake detector firing
// forever and paints the excited (heart-eyes) face. Calibrating this from
// the resting 1 g vector works on genuine and clone modules alike.
float accelLsbPerG = ACCEL_SENS;

float roll = 0, pitch = 0;
float baselineRoll = 0, baselinePitch = 0;
float tiltRoll = 0, tiltPitch = 0;
float filteredRoll = 0, filteredPitch = 0;
float gyroBiasX = 0, gyroBiasY = 0, gyroBiasZ = 0;

unsigned long lastMotionRead = 0;
unsigned long lastMotionMicros = 0;
const unsigned long MOTION_INTERVAL_MS = 40;   // 25 Hz is plenty for eye-follow

int shakeSamples = 0;
unsigned long lastShakeTime = 0;
const unsigned long SHAKE_COOLDOWN_MS = 1800;
int imuFailCount = 0;

// ----- WiFi -----
bool ntpStarted = false;
unsigned long ntpLastSync = 0;
bool wifiApActive = false;      // setup portal (SoftAP) is up
bool wifiSkipSta = false;       // don't try the saved networks this boot
bool wifiApHoldHandled = false; // 3 s hold already switched the portal on
bool wifiForgetHandled = false; // 10 s hold already wiped the networks

#define WIFI_MAX_NETS 4
#define WIFI_TRY_TIMEOUT_MS 10000UL
#define WIFI_AP_ON_MS 300000UL       // portal auto-off 5 min after it connects
#define WIFI_AP_HOLD_MS 3000UL       // hold the button this long to enable it
#define WIFI_FORGET_HOLD_MS 10000UL  // hold this long to forget all networks
#define WIFI_SETUP_AP_SSID "CuteDeskAssistant"   // 17 chars: fits the OLED setup box

struct WifiNet {
  char ssid[33];
  char pass[65];
};

WifiNet wifiNets[WIFI_MAX_NETS];
uint8_t wifiNetCount = 0;
uint8_t wifiTryIndex = 0;
uint8_t wifiStartIndex = 0;   // first network to try (the last good one)
uint8_t wifiAttempts = 0;     // how many networks this pass has tried
int8_t  wifiLastGood = -1;
unsigned long wifiTryAt = 0;
unsigned long wifiApUntil = 0;
unsigned long wifiRetryAt = 0;   // when to re-try the list after all failed
char wifiApPass[16] = "";       // built from the chip MAC, e.g. "cute-3f2a"

enum WifiPhase { WIFI_PHASE_IDLE, WIFI_PHASE_TRYING, WIFI_PHASE_OK };
WifiPhase wifiPhase = WIFI_PHASE_IDLE;

// Last attempt diagnostics, shown on the serial log and via /api/wifi/scan.
int8_t  wifiLastAttempt = -1;   // index of the network we began connecting to
uint8_t wifiLastStatus = 0;     // wl_status_t seen when the attempt timed out
uint8_t wifiLastReason = 0;     // last WIFI_EVENT_STA_DISCONNECTED reason
bool    wifiEverConnected = false;

// Defined after matrix_ui.h is included (they use Preferences / DNSServer)
void wifiSaveNets();
int8_t wifiAddNet(const char* ssid, const char* pass);
void wifiClearNets();
int8_t wifiMoveNetToFront(uint8_t index);

// ----- weather (shared between loop() and the weather task) -----
struct DayForecast {
  float tmax;
  float tmin;
  float rain;          // chance of rain, %
  int code;
};

struct WeatherData {
  float temp;
  float feels;
  float humidity;
  float wind;
  int code;

  // Tomorrow's outlook and air quality, filled by the same task
  float tmax;
  float tmin;
  float rain;          // chance of rain, %
  int tomorrowCode;
  int aqi;             // European AQI, -1 = unknown
  float pm25;
  bool forecastValid;
  bool isDay;          // from the API's is_day flag
  int rainNextHour;    // max precipitation probability in the next 3 h, %

  // Tomorrow, +2 and +3 days. fc[0] mirrors the tomorrow fields above.
  DayForecast fc[3];
};

WeatherData weather = {};
bool weatherValid = false;
char weatherError[24] = "";
unsigned long weatherUpdatedAt = 0;

volatile bool weatherLoading = false;
volatile unsigned long nextWeatherAttempt = 0;
volatile bool screenDirty = true;

SemaphoreHandle_t weatherMutex = nullptr;
TaskHandle_t weatherTaskHandle = nullptr;

// ----- weather-reactive expressions -----
bool weatherExpressionActive = false;
unsigned long lastManualExpressionChange = 0;
const unsigned long WEATHER_EXPRESSION_LOCKOUT_MS = 60000UL;
int lastWeatherExpression = -1;   // -1 = "nothing applied yet"

// Expression picker. "Auto" keeps the weather reaction alive and can also
// rotate through the whole face set while the desk sits idle. 0 seconds
// means "weather only", which is the original behaviour.
bool expressionAuto = true;
uint8_t expressionIntervalSec = 0;
unsigned long lastFaceRequestAt = 0;

// Auto-dim at night (from the API's is_day flag) and rain alerts.
bool nightAutoDim = true;
bool rainAlertsEnabled = true;

// Optional calendar countdown event, set from the web UI.
uint32_t calEventDay = 0;        // days since 1970-01-01 (UTC)
char calEventLabel[20] = "";

// ----- page transitions -----
bool transitionActive = false;
unsigned long transitionStart = 0;
const unsigned long TRANSITION_DURATION_MS = 150;

// ----- info pages -----
unsigned long lastScreenRefresh = 0;
time_t lastClockSecond = 0;

// =====================================================
// FOCUS (POMODORO) STATE
// =====================================================

enum PomoPhase { POMO_IDLE, POMO_FOCUS, POMO_BREAK };

PomoPhase pomoPhase = POMO_IDLE;
bool pomoPaused = false;
unsigned long pomoEndMs = 0;
unsigned long pomoRemainMs = 0;
unsigned long pomoWorkMs = 25UL * 60UL * 1000UL;
unsigned long pomoBreakMs = 5UL * 60UL * 1000UL;
uint8_t pomoDoneToday = 0;
uint32_t pomoDayKey = 0;

// Last 7 days of completed sessions, indexed by dayKey % 7.
struct PomoHistory {
  uint32_t day[7];
  uint8_t count[7];
};
PomoHistory pomoHist = {};
unsigned long pomoLongBreakMs = 15UL * 60UL * 1000UL;

// =====================================================
// ALARM STATE (defined early so the prototype generator sees it)
// =====================================================

#define ALARM_SLOTS 3
#define ALARM_DAYS_ALL      0x7F   // bit0 = Sunday
#define ALARM_DAYS_WEEKDAYS 0x3E   // Mon-Fri
#define ALARM_DAYS_WEEKENDS 0x41   // Sat+Sun

struct AlarmSlot {
  uint8_t hour;
  uint8_t minute;
  uint8_t days;
  bool enabled;
  uint32_t lastDay;      // local day key of the last ring
};

AlarmSlot alarms[ALARM_SLOTS] = {
  { 7, 30, ALARM_DAYS_ALL,      false, 0 },
  { 8,  0, ALARM_DAYS_WEEKDAYS, false, 0 },
  { 9,  0, ALARM_DAYS_WEEKENDS, false, 0 },
};

// Quiet hours silence the UI beeps (button taps, page changes) at
// night. Timer and focus alerts still sound - you asked for those.
// The alarm clock ignores both mute and quiet hours.
bool quietHoursEnabled = true;
uint8_t quietStartHour = 22;
uint8_t quietEndHour = 7;

// Alarm runtime state (declared here so matrix_ui.h can see it).
uint8_t alarmSlot = 0;
uint8_t alarmField = 0;        // 0 = hour, 1 = minute, 2 = days
bool alarmRinging = false;
unsigned long alarmRingUntil = 0;
unsigned long alarmRepeatAt = 0;
unsigned long alarmRingStart = 0;
unsigned long alarmSnoozeUntil = 0;

// Defined further down, but matrix_ui.h needs them first
unsigned long pomoRemaining(unsigned long now);
void pomoToggle(unsigned long now);
void pomoReset(unsigned long now);
void pomoSetTimes(unsigned long workSec, unsigned long breakSec);
void focusLoadStats();
void focusSaveStats();
void focusFlushNow();
bool quietHoursActive();
void closeSettingsMenu();
void applyTimezone();
void alarmDismiss();

// =====================================================
// MINI GAME STATE (one button: tap = jump) - dinosaur runner
// =====================================================

#define GAME_FRAME_MS 33UL
#define GAME_EXIT_HOLD_MS 1500UL   // hold this long on the game page to leave it
#define GAME_GROUND_Y 54           // y of the ground line
#define GAME_DINO_X 10             // left edge of the dino sprite
#define GAME_DINO_TOP (GAME_GROUND_Y - 22)  // sprite top while grounded (feet at +22)
#define GAME_OBSTACLES 4

struct GameObstacle {
  float x;
  uint8_t w;
  uint8_t h;
  bool active;
};

bool gameRunning = false;
bool gameOver = false;
bool gamePaused = false;
bool gameExitHoldHandled = false;
uint16_t gameScore = 0;
uint16_t gameBest = 0;
float gameDinoY = GAME_DINO_TOP;   // sprite top
float gameDinoV = 0.0f;            // vertical velocity, px/s (+down)
float gameDistance = 0.0f;         // px travelled this run (drives the score)
float gameSpawnIn = 0.0f;          // seconds until the next obstacle
float gameLegPx = 0.0f;            // leg-animation accumulator (px travelled)
unsigned long gameLastStep = 0;
GameObstacle gameObstacles[GAME_OBSTACLES];

void gameJump(unsigned long now);
void gameReset();

// =====================================================
// FORWARD DECLARATIONS
// =====================================================

// Defined early so Arduino's generated prototypes can see it.
struct BeepStep {
  uint16_t onMs;
  uint16_t gapMs;
};

void changePage(ScreenPage page, bool animate = true);
void renderCurrentPage();
void registerActivity(unsigned long now);
void requestExpression(Expression e);
void setReaction(MotionReaction r, unsigned long duration);
void markWeatherSuggestionConsumed();
void startPetting(unsigned long now);
void stopPetting(unsigned long now);
bool configureMPU();
void finishRender();

// =====================================================
// SMALL HELPERS
// =====================================================

static inline int iround(float v) { return (int)lroundf(v); }

// Rollover-safe "has this deadline passed?" (millis() wraps after ~49 days;
// a plain now >= deadline breaks at that moment, this does not).
static inline bool reached(unsigned long now, unsigned long deadline) {
  return (long)(now - deadline) >= 0;
}

static inline unsigned long elapsed(unsigned long now, unsigned long since) {
  return now - since;
}

static float wrap180(float a) {
  a = fmodf(a + 180.0f, 360.0f);
  if (a < 0) a += 360.0f;
  return a - 180.0f;
}

static float angleDifference(float angle, float reference) {
  return wrap180(angle - reference);
}

static float deadband(float v, float w) {
  if (v > w) return v - w;
  if (v < -w) return v + w;
  return 0.0f;
}

static float easeInQuad(float t) { return t * t; }
static float easeOutQuad(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }

// =====================================================
// BUZZER (active buzzer module)
// =====================================================

// These 3.3-5 V modules usually use an 8550 PNP driver, so the
// signal is active LOW: LOW = sound, HIGH = silence. If yours is
// the opposite, send 'i' in the Serial Monitor (no reflash) or
// flip buzzerActiveLow above.

static const BeepStep BEEP_TAP[]    = { { 18, 0 } };
static const BeepStep BEEP_DOUBLE[] = { { 40, 55 }, { 40, 0 } };
static const BeepStep BEEP_FOCUS[]  = { { 80, 70 }, { 80, 70 }, { 160, 0 } };
static const BeepStep BEEP_BREAK[]  = { { 120, 80 }, { 120, 0 } };
static const BeepStep BEEP_TIMER[]  = {
  { 130, 120 }, { 130, 120 }, { 130, 120 }, { 130, 700 }
};

// A soft, purr-like rattle used while the head is being petted.
static const BeepStep BEEP_PURR[] = {
  { 12, 38 }, { 12, 38 }, { 12, 38 }, { 12, 38 },
  { 12, 38 }, { 12, 38 }, { 12, 38 }, { 12, 0 }
};

static const BeepStep* buzzerSeq = nullptr;
static uint8_t buzzerSeqLen = 0;
static uint8_t buzzerSeqIdx = 0;
static bool buzzerSounding = false;
static unsigned long buzzerNextAt = 0;

static inline int buzzerOnLevel()  { return buzzerActiveLow ? LOW : HIGH; }
static inline int buzzerOffLevel() { return buzzerActiveLow ? HIGH : LOW; }

void buzzerInit() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, buzzerOffLevel());
}

void buzzerStop() {
  buzzerSeq = nullptr;
  buzzerSounding = false;
  digitalWrite(BUZZER_PIN, buzzerOffLevel());
}

// Always sounds, even while muted. Used by the Serial test and by the
// "mute off" confirmation, so you hear something the moment it unmutes.
void buzzerStart(const BeepStep* seq, uint8_t len) {
  if (!seq || len == 0) return;

  buzzerSeq = seq;
  buzzerSeqLen = len;
  buzzerSeqIdx = 0;
  buzzerSounding = true;

  digitalWrite(BUZZER_PIN, buzzerOnLevel());
  buzzerNextAt = millis() + seq[0].onMs;
}

// Normal entry point for every UI beep: honours the mute setting and
// the quiet-hours window. The alarm clock calls buzzerStart() instead,
// because an alarm you slept through is useless.
void buzzerPlay(const BeepStep* seq, uint8_t len) {
  if (!buzzerEnabled) return;
  if (quietHoursActive()) return;
  buzzerStart(seq, len);
}

// Something the user explicitly asked for (timer done, focus finished).
// Mute still silences it, but quiet hours do not - you set the timer
// on purpose, even at 23:40.
void buzzerAlert(const BeepStep* seq, uint8_t len) {
  if (!buzzerEnabled) return;
  buzzerStart(seq, len);
}

// Non-blocking: call every loop so the display never stutters.
void updateBuzzer(unsigned long now) {
  if (!buzzerSeq) return;

  if ((long)(now - buzzerNextAt) < 0) return;

  if (buzzerSounding) {
    digitalWrite(BUZZER_PIN, buzzerOffLevel());
    buzzerSounding = false;

    if (buzzerSeq[buzzerSeqIdx].gapMs == 0 ||
        buzzerSeqIdx + 1 >= buzzerSeqLen) {
      buzzerSeq = nullptr;
      return;
    }

    buzzerNextAt = now + buzzerSeq[buzzerSeqIdx].gapMs;
  } else {
    buzzerSeqIdx++;
    buzzerSounding = true;

    digitalWrite(BUZZER_PIN, buzzerOnLevel());
    buzzerNextAt = now + buzzerSeq[buzzerSeqIdx].onMs;
  }
}

// Serial test commands: b = test pattern, i = invert, m = mute, s = silence.
void handleBuzzerSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == 'b' || c == 'B') {
      buzzerStart(BEEP_TIMER, sizeof(BEEP_TIMER) / sizeof(BEEP_TIMER[0]));
      Serial.println("Buzzer test");
    } else if (c == 'i' || c == 'I') {
      buzzerActiveLow = !buzzerActiveLow;
      buzzerStop();
      Serial.print("Buzzer trigger: ");
      Serial.println(buzzerActiveLow ? "LOW = sound" : "HIGH = sound");
    } else if (c == 'm' || c == 'M') {
      buzzerEnabled = !buzzerEnabled;
      buzzerStop();
      focusSaveStats();
      Serial.print("Buzzer: ");
      Serial.println(buzzerEnabled ? "ON" : "MUTED");
      if (buzzerEnabled) {
        buzzerStart(BEEP_DOUBLE, sizeof(BEEP_DOUBLE) / sizeof(BEEP_DOUBLE[0]));
      }
    } else if (c == 's' || c == 'S') {
      buzzerStop();
      Serial.println("Buzzer off");
    } else if (c == 'l' || c == 'L') {
      Serial.print("Saved WiFi:");
      for (uint8_t i = 0; i < wifiNetCount; i++) {
        Serial.print(" [");
        Serial.print(i);
        Serial.print("] ");
        Serial.print(wifiNets[i].ssid);
      }
      Serial.println();
    } else if (c >= '1' && c <= '4') {
      // Test shortcut: prefer saved network 1..4 and reboot to join it.
      uint8_t i = (uint8_t)(c - '1');
      if (i < wifiNetCount) {
        Serial.print("WiFi preferring: ");
        Serial.println(wifiNets[i].ssid);
        wifiMoveNetToFront(i);
        focusFlushNow();
        Serial.println("Restarting to join it");
        delay(300);
        ESP.restart();
      }
    }
  }
}

// Raw touch state: true while the sensor is being touched.
bool readTouchRaw() {
#if TOUCH_IS_CAPACITIVE_PAD
  return touchRead(TOUCH_PIN) < TOUCH_PAD_THRESHOLD;
#else
  return digitalRead(TOUCH_PIN) == HIGH;
#endif
}

// =====================================================
// STOPWATCH & TIMER ENGINE
// =====================================================

// ----- stopwatch -----
bool stopwatchRunning = false;
unsigned long stopwatchAccumMs = 0;
unsigned long stopwatchStartMs = 0;

#define STOPWATCH_LAPS 3
unsigned long stopwatchLapMs[STOPWATCH_LAPS];
uint8_t stopwatchLapCount = 0;
unsigned long stopwatchLapTotalMs = 0;
unsigned long stopwatchLapShownUntil = 0;

unsigned long stopwatchElapsed(unsigned long now) {
  return stopwatchAccumMs + (stopwatchRunning ? (now - stopwatchStartMs) : 0UL);
}

unsigned long stopwatchBestLap() {
  unsigned long best = 0;
  for (uint8_t i = 0; i < stopwatchLapCount; i++) {
    if (best == 0 || stopwatchLapMs[i] < best) best = stopwatchLapMs[i];
  }
  return best;
}

void stopwatchLap(unsigned long now) {
  unsigned long total = stopwatchElapsed(now);

  // Nothing meaningful to record before the first 10 ms.
  if (total < 10UL) return;

  unsigned long lap = total - stopwatchLapTotalMs;
  if (lap < 10UL) return;

  stopwatchLapTotalMs = total;

  if (stopwatchLapCount < STOPWATCH_LAPS) {
    stopwatchLapMs[stopwatchLapCount++] = lap;
  } else {
    for (uint8_t i = 1; i < STOPWATCH_LAPS; i++) {
      stopwatchLapMs[i - 1] = stopwatchLapMs[i];
    }
    stopwatchLapMs[STOPWATCH_LAPS - 1] = lap;
  }

  stopwatchLapShownUntil = now + 4000UL;
  screenDirty = true;

  Serial.print("Lap ");
  Serial.println(stopwatchLapCount);
}

void stopwatchStart(unsigned long now) {
  if (stopwatchRunning) return;
  stopwatchStartMs = now;
  stopwatchRunning = true;
  screenDirty = true;
}

void stopwatchStop(unsigned long now) {
  if (!stopwatchRunning) return;
  stopwatchAccumMs += now - stopwatchStartMs;
  stopwatchRunning = false;
  screenDirty = true;
}

void stopwatchToggle(unsigned long now) {
  if (stopwatchRunning) stopwatchStop(now);
  else stopwatchStart(now);
}

void stopwatchReset() {
  stopwatchRunning = false;
  stopwatchAccumMs = 0;
  stopwatchLapCount = 0;
  stopwatchLapTotalMs = 0;
  stopwatchLapShownUntil = 0;
  screenDirty = true;
}

// ----- countdown timer -----
enum TimerState { TIMER_IDLE, TIMER_RUNNING, TIMER_PAUSED, TIMER_DONE };

const uint16_t timerPresetSec[] = { 60, 180, 300, 600, 900, 1800, 3600 };
const uint8_t TIMER_PRESET_COUNT = sizeof(timerPresetSec) / sizeof(timerPresetSec[0]);

TimerState timerState = TIMER_IDLE;
unsigned long timerDurationMs = 5UL * 60UL * 1000UL;
unsigned long timerRemainingMs = 5UL * 60UL * 1000UL;
unsigned long timerEndMs = 0;
uint8_t timerPresetIndex = 2;              // 5 minutes
bool timerAlertActive = false;
unsigned long timerAlertUntil = 0;
unsigned long timerAlarmNextAt = 0;

unsigned long timerRemaining(unsigned long now) {
  if (timerState == TIMER_RUNNING) {
    long left = (long)(timerEndMs - now);
    return left > 0 ? (unsigned long)left : 0UL;
  }
  return timerRemainingMs;
}

void timerSetDuration(unsigned long seconds) {
  seconds = constrain(seconds, 1UL, 7200UL);   // 1 s .. 2 h
  timerDurationMs = seconds * 1000UL;
  timerRemainingMs = timerDurationMs;
  timerState = TIMER_IDLE;
  timerAlertActive = false;
  timerPresetIndex = 255;                     // custom value
  buzzerStop();
  screenDirty = true;
}

void timerReset() {
  timerState = TIMER_IDLE;
  timerRemainingMs = timerDurationMs;
  timerAlertActive = false;
  buzzerStop();
  screenDirty = true;
}

void timerStart(unsigned long now) {
  if (timerState == TIMER_DONE) timerReset();
  if (timerRemainingMs == 0) timerRemainingMs = timerDurationMs;
  timerEndMs = now + timerRemainingMs;
  timerState = TIMER_RUNNING;
  timerAlertActive = false;
  buzzerStop();
  screenDirty = true;
}

void timerPause(unsigned long now) {
  if (timerState != TIMER_RUNNING) return;
  long left = (long)(timerEndMs - now);
  timerRemainingMs = left > 0 ? (unsigned long)left : 0UL;
  timerState = TIMER_PAUSED;
  screenDirty = true;
}

void timerToggle(unsigned long now) {
  if (timerState == TIMER_RUNNING) timerPause(now);
  else if (timerState == TIMER_DONE) timerReset();
  else timerStart(now);
}

void timerNextPreset() {
  if (timerPresetIndex >= TIMER_PRESET_COUNT) timerPresetIndex = 0;
  else timerPresetIndex = (timerPresetIndex + 1) % TIMER_PRESET_COUNT;

  timerDurationMs = (unsigned long)timerPresetSec[timerPresetIndex] * 1000UL;
  timerRemainingMs = timerDurationMs;
  timerState = TIMER_IDLE;
  screenDirty = true;
}

// Touch gestures used by the two new pages
void timerTapAction(unsigned long now) {
  if (timerState == TIMER_IDLE) timerNextPreset();
  else if (timerState == TIMER_RUNNING) timerPause(now);
  else if (timerState == TIMER_PAUSED) timerStart(now);
  else timerReset();
}

void timerHoldAction(unsigned long now) {
  if (timerState == TIMER_IDLE) timerStart(now);
  else timerReset();
}

// B2 hold on the timer page: add one minute to whatever is set.
void timerAddMinute(unsigned long now) {
  (void)now;
  const unsigned long add = 60000UL;

  if (timerState == TIMER_DONE) timerReset();
  if (timerDurationMs + add > 7200000UL) return;   // keep the 2 h cap

  timerDurationMs += add;

  if (timerState == TIMER_RUNNING) {
    timerEndMs += add;
  } else {
    timerRemainingMs += add;
  }

  screenDirty = true;
  Serial.println("Timer +1 minute");
}

// Runs every loop, even when the timer page is not visible.
void updateTimer(unsigned long now) {
  if (timerState == TIMER_RUNNING) {
    long left = (long)(timerEndMs - now);

    if (left <= 0) {
      timerState = TIMER_DONE;
      timerRemainingMs = 0;
      timerAlertActive = true;
      timerAlertUntil = now + 3000UL;       // pull the page up for 3 s
      registerActivity(now);                // wake / un-dim the OLED
      requestExpression(SURPRISED_EYES);
      screenDirty = true;
      Serial.println("Timer finished");

      buzzerAlert(BEEP_TIMER, sizeof(BEEP_TIMER) / sizeof(BEEP_TIMER[0]));
      timerAlarmNextAt = now + 2600UL;
    } else {
      timerRemainingMs = (unsigned long)left;
    }
  }

  if (timerAlertActive) {
    if (reached(now, timerAlertUntil)) {
      timerAlertActive = false;
    } else if (currentPage != TIMER_PAGE) {
      changePage(TIMER_PAGE);               // retries until the wipe finishes
    }
  }

  // Keep nagging every 2.6 s until the timer is reset.
  if (timerState == TIMER_DONE && !buzzerSeq &&
      (long)(now - timerAlarmNextAt) >= 0) {
    buzzerAlert(BEEP_TIMER, sizeof(BEEP_TIMER) / sizeof(BEEP_TIMER[0]));
    timerAlarmNextAt = now + 2600UL;
  }
}

// =====================================================
// DISPLAY HELPERS
// =====================================================

void drawHeader(const char* title) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 1);
  display.print(title);
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);
}

void drawCenteredText(const char* text, int y, int size = 1) {
  display.setTextSize(size);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);

  display.setCursor((SCREEN_WIDTH - (int)w) / 2, y);
  display.print(text);
}

static void oledCommand(uint8_t c) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x00);   // control byte: command stream
  Wire.write(c);
  Wire.endTransmission();
}

// Drop-in replacement for display.display() that only sends changed
// 8-pixel-tall pages.
void displayFlush() {
  if (!oledPresent) return;   // headless mode: panel missing, skip the bus traffic
  uint8_t* buf = display.getBuffer();
  if (!buf) { display.display(); return; }

  unsigned long t0 = micros();

  if (!oledShadowValid) {
    // Page addressing mode: 0xB0..0xB7 selects the page, then the
    // column pointer is set with 0x00/0x10.
    oledCommand(0x20);
    oledCommand(0x02);
    memset(oledShadow, 0xFF, sizeof(oledShadow));   // force every page out
    oledShadowValid = true;
  }

  const int pages = SCREEN_HEIGHT / 8;

  for (int page = 0; page < pages; page++) {
    const uint8_t* src = buf + page * SCREEN_WIDTH;
    uint8_t* dst = oledShadow + page * SCREEN_WIDTH;

    if (memcmp(src, dst, SCREEN_WIDTH) == 0) continue;

    Wire.beginTransmission(OLED_ADDR);
    Wire.write((uint8_t)0x00);
    Wire.write((uint8_t)(0xB0 | page));
    Wire.write((uint8_t)0x00);   // column low nibble
    Wire.write((uint8_t)0x10);   // column high nibble
    Wire.endTransmission();

    // 64-byte chunks: 65 bytes per transfer fits the ESP32 Wire buffer.
    for (int off = 0; off < SCREEN_WIDTH; off += 64) {
      Wire.beginTransmission(OLED_ADDR);
      Wire.write((uint8_t)0x40);
      Wire.write(src + off, 64);
      Wire.endTransmission();
    }

    memcpy(dst, src, SCREEN_WIDTH);
  }

  flushTimeUs = micros() - t0;
}

void showBootMessage(const char* line1, const char* line2) {
  display.clearDisplay();
  drawCenteredText(line1, 20);
  drawCenteredText(line2, 36);
  displayFlush();
}

// =====================================================
// PAGE TRANSITION RENDERING
// =====================================================

// Applies a vertical wipe reveal effect while a transition is active,
// then sends the buffer to the OLED. All draw functions call this
// instead of display.display() directly.
void finishRender() {
  if (transitionActive) {
    unsigned long now = millis();
    float progress = (float)elapsed(now, transitionStart) / TRANSITION_DURATION_MS;

    if (progress >= 1.0f) {
      transitionActive = false;
      transitionSnapshotValid = false;
    } else {
      // Capture the clean page the first time through. Later frames
      // reuse it via renderTransitionFast() instead of redrawing.
      if (!transitionSnapshotValid) {
        memcpy(transitionSnapshot, display.getBuffer(), sizeof(transitionSnapshot));
        transitionSnapshotValid = true;
      }

      float eased = easeOutQuad(progress);
      int revealY = (int)(eased * 64.0f);

      // Black out everything below the reveal line
      if (revealY < 63) {
        display.fillRect(0, revealY, 128, 64 - revealY, SSD1306_BLACK);
      }
    }
  }

  displayFlush();
}

// Fast path for wipe frames: restore the snapshot, mask, flush. Skips
// the page's draw code entirely (no text layout, no trig, no clear).
bool renderTransitionFast(unsigned long now) {
  if (!transitionActive || !transitionSnapshotValid) return false;

  uint8_t* buf = display.getBuffer();
  if (!buf) return false;

  memcpy(buf, transitionSnapshot, sizeof(transitionSnapshot));

  float progress = (float)elapsed(now, transitionStart) / TRANSITION_DURATION_MS;

  if (progress >= 1.0f) {
    transitionActive = false;
    transitionSnapshotValid = false;
  } else {
    float eased = easeOutQuad(progress);
    int revealY = (int)(eased * 64.0f);

    if (revealY < 63) {
      display.fillRect(0, revealY, 128, 64 - revealY, SSD1306_BLACK);
    }
  }

  displayFlush();
  return true;
}

// =====================================================
// CANVAS WEB UI (full 128x64 screen, see matrix_ui.h)
// =====================================================

#include "matrix_ui.h"

// =====================================================
// GRAPHICS PRIMITIVES
// =====================================================

void fillEllipse(int cx, int cy, int rx, int ry, uint16_t color) {
  if (rx <= 0 || ry <= 0) return;

  for (int y = -ry; y <= ry; y++) {
    float yy = (float)y / ry;
    float inside = 1.0f - yy * yy;

    if (inside >= 0) {
      int x = (int)(rx * sqrtf(inside) + 0.5f);
      display.drawFastHLine(cx - x, cy + y, x * 2 + 1, color);
    }
  }
}

void drawThickLine(int x1, int y1, int x2, int y2, uint16_t color, int thickness = 3) {
  for (int i = -(thickness / 2); i <= thickness / 2; i++) {
    display.drawLine(x1, y1 + i, x2, y2 + i, color);
  }
}

void drawCheeks() {
  drawBlush(17, 50);
  drawBlush(111, 50);
}

void drawSmile() {
  drawThickLine(55 + faceLeanX, 49 + faceLeanY, 61 + faceLeanX, 54 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(61 + faceLeanX, 54 + faceLeanY, 67 + faceLeanX, 54 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(67 + faceLeanX, 54 + faceLeanY, 73 + faceLeanX, 49 + faceLeanY, SSD1306_WHITE, 2);
}

void drawClosedEye(int cx, int cy) {
  cx += faceLeanX;
  cy += faceLeanY;
  drawThickLine(cx - 18, cy + 2, cx, cy - 3, SSD1306_WHITE, 3);
  drawThickLine(cx, cy - 3, cx + 18, cy + 2, SSD1306_WHITE, 3);
}

void drawSparkle(int cx, int cy, int r) {
  display.drawFastHLine(cx - r, cy, 2 * r + 1, SSD1306_WHITE);
  display.drawFastVLine(cx, cy - r, 2 * r + 1, SSD1306_WHITE);
}

// Sparkle radius that flips between two sizes, so decorations twinkle.
int twinkleR(unsigned int phase) {
  return ((millis() / 220 + phase) & 1) ? 3 : 1;
}

// Soft fuming puffs used by the angry face.
void drawFume(int cx, int cy, int r) {
  display.drawCircle(cx, cy, r, SSD1306_WHITE);
  display.drawCircle(cx + r + 2, cy - r, r, SSD1306_WHITE);
}

void drawStar(int cx, int cy) {
  display.drawLine(cx - 5, cy, cx + 5, cy, SSD1306_WHITE);
  display.drawLine(cx, cy - 5, cx, cy + 5, SSD1306_WHITE);
  display.drawLine(cx - 3, cy - 3, cx + 3, cy + 3, SSD1306_WHITE);
  display.drawLine(cx + 3, cy - 3, cx - 3, cy + 3, SSD1306_WHITE);
}

// A spiral drawn in black on a white eyeball. "phase" rotates it.
void drawSpiral(int cx, int cy, float phase) {
  cx += faceLeanX;
  cy += faceLeanY;
  float px = cx, py = cy;

  for (int i = 1; i <= 28; i++) {
    float a = i * 0.45f + phase;
    float r = i * 0.33f;
    float x = cx + r * cosf(a);
    float y = cy + r * sinf(a);

    display.drawLine(iround(px), iround(py), iround(x), iround(y), SSD1306_BLACK);

    px = x;
    py = y;
  }
}

// A 4-pointed star drawn in black on a white eyeball
void drawStarPupil(int cx, int cy, float phase) {
  cx += faceLeanX;
  cy += faceLeanY;
  int r = 8;

  for (int i = 0; i < 4; i++) {
    float a = phase + i * (PI_F / 2.0f);
    float a1 = a - 0.4f;
    float a2 = a + 0.4f;

    int tipX = cx + iround(r * cosf(a));
    int tipY = cy + iround(r * sinf(a));
    int baseX1 = cx + iround(3 * cosf(a1));
    int baseY1 = cy + iround(3 * sinf(a1));
    int baseX2 = cx + iround(3 * cosf(a2));
    int baseY2 = cy + iround(3 * sinf(a2));

    display.fillTriangle(tipX, tipY, baseX1, baseY1, baseX2, baseY2, SSD1306_BLACK);
  }

  display.fillCircle(cx, cy, 2, SSD1306_BLACK);
}

// A teardrop: small circle with a pointed top
void drawTeardrop(int cx, int cy) {
  display.fillCircle(cx, cy, 2, SSD1306_WHITE);
  display.drawPixel(cx, cy - 3, SSD1306_WHITE);
  display.drawLine(cx - 1, cy - 2, cx, cy - 3, SSD1306_WHITE);
  display.drawLine(cx + 1, cy - 2, cx, cy - 3, SSD1306_WHITE);
}

// =====================================================
// UI KIT
// Shared widgets for the info pages: rounded chips, ring
// gauges, meters and small weather icons. Plain GFX calls,
// fixed char buffers, no String and no allocations.
// =====================================================

int textWidth(const char* text, int size = 1) {
  int16_t x1, y1;
  uint16_t w, h;

  display.setTextSize(size);
  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  return (int)w;
}

void drawRightText(const char* text, int rightX, int y, int size = 1) {
  int w = textWidth(text, size);

  display.setTextSize(size);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(rightX - w, y);
  display.print(text);
}

// Filled or outlined rounded pill. Returns the width it used.
int drawChip(int x, int y, const char* text, bool filled = false) {
  int w = textWidth(text) + 8;

  if (filled) {
    display.fillRoundRect(x, y, w, 11, 5, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  } else {
    display.drawRoundRect(x, y, w, 11, 5, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
  }

  display.setTextSize(1);
  display.setCursor(x + 4, y + 2);
  display.print(text);
  display.setTextColor(SSD1306_WHITE);
  return w;
}

void drawRightChip(int rightX, int y, const char* text, bool filled = false) {
  drawChip(rightX - (textWidth(text) + 8), y, text, filled);
}

// Dotted circle: a light track for the ring gauges.
void drawDottedCircle(int cx, int cy, int r) {
  for (int a = 0; a < 360; a += 12) {
    float rad = a * (PI_F / 180.0f);
    display.drawPixel(cx + iround(r * cosf(rad)),
                      cy + iround(r * sinf(rad)), SSD1306_WHITE);
  }
}

// Arc in degrees, 0 = 3 o'clock, growing clockwise on screen.
void drawArc(int cx, int cy, int r, int a0, int a1, int thickness) {
  int steps = max(2, a1 - a0);

  for (int i = 0; i <= steps; i++) {
    float a = (a0 + (a1 - a0) * (float)i / (float)steps) * (PI_F / 180.0f);
    int x = cx + iround(r * cosf(a));
    int y = cy + iround(r * sinf(a));

    if (thickness <= 1) display.drawPixel(x, y, SSD1306_WHITE);
    else display.fillCircle(x, y, thickness / 2, SSD1306_WHITE);
  }
}

// Ring gauge: frac 0..1 drawn clockwise from 12 o'clock.
void drawRingGauge(int cx, int cy, int r, int thickness, float frac) {
  drawDottedCircle(cx, cy, r);

  if (frac <= 0) return;
  if (frac > 1) frac = 1;

  int end = -90 + (int)(frac * 360.0f + 0.5f);
  drawArc(cx, cy, r, -90, end, thickness);
}

// Thin progress bar with rounded ends.
void drawBar(int x, int y, int w, int h, float frac) {
  display.drawRoundRect(x, y, w, h, h / 2, SSD1306_WHITE);

  if (frac <= 0) return;
  if (frac > 1) frac = 1;

  int inner = w - 2;
  int fill = (int)(inner * frac + 0.5f);
  if (fill < 1) fill = 1;

  display.fillRect(x + 1, y + 1, fill, h - 2, SSD1306_WHITE);
}

// Four-segment signal meter, level 0..4.
void drawSignalMeter(int x, int y, int w, int h, int level) {
  const int gap = 2;
  int seg = (w - gap * 3) / 4;

  for (int i = 0; i < 4; i++) {
    int sx = x + i * (seg + gap);

    if (i < level) display.fillRoundRect(sx, y, seg, h, 2, SSD1306_WHITE);
    else display.drawRoundRect(sx, y, seg, h, 2, SSD1306_WHITE);
  }
}

// Rounded stat card: small label on top, value underneath.
void drawStatCard(int x, int y, int w, int h,
                  const char* label, const char* value, int valueSize = 2) {
  display.drawRoundRect(x, y, w, h, 5, SSD1306_WHITE);

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(x + 5, y + 2);
  display.print(label);

  display.setTextSize(valueSize);
  display.setCursor(x + 5, (valueSize >= 2) ? y + 9 : y + 13);
  display.print(value);
}

// Soft dithered blush patch, so the cheeks read as colour instead of dots.
void drawBlush(int cx, int cy) {
  cx += faceLeanX;
  cy += faceLeanY;
  for (int y = -2; y <= 2; y++) {
    int half = (y == -2 || y == 2) ? 3 : 5;

    for (int x = -half; x <= half; x++) {
      if (((x + y) & 1) == 0) display.drawPixel(cx + x, cy + y, SSD1306_WHITE);
    }
  }
}

// Tiny "w" cat mouth.
void drawCatMouth(int cx, int cy) {
  cx += faceLeanX;
  cy += faceLeanY;
  drawThickLine(cx - 5, cy - 1, cx - 2, cy + 1, SSD1306_WHITE, 1);
  drawThickLine(cx - 2, cy + 1, cx, cy - 1, SSD1306_WHITE, 1);
  drawThickLine(cx, cy - 1, cx + 2, cy + 1, SSD1306_WHITE, 1);
  drawThickLine(cx + 2, cy + 1, cx + 5, cy - 1, SSD1306_WHITE, 1);
}

// ---- weather glyphs -------------------------------------------------
// All icons live in a 14*s x 13*s box whose top-left corner is (x, y).

void drawSunIcon(int cx, int cy, int s) {
  display.fillCircle(cx, cy, 3 * s, SSD1306_WHITE);

  for (int i = 0; i < 8; i++) {
    float a = i * (PI_F / 4.0f);
    int x1 = cx + iround(4.4f * s * cosf(a));
    int y1 = cy + iround(4.4f * s * sinf(a));
    int x2 = cx + iround(5.8f * s * cosf(a));
    int y2 = cy + iround(5.8f * s * sinf(a));

    display.drawLine(x1, y1, x2, y2, SSD1306_WHITE);
    if (s >= 2) display.drawLine(x1 + 1, y1, x2 + 1, y2, SSD1306_WHITE);
  }
}

void drawCloudIcon(int cx, int cy, int s) {
  display.fillCircle(cx - 3 * s, cy, 2 * s, SSD1306_WHITE);
  display.fillCircle(cx + 3 * s, cy, 2 * s, SSD1306_WHITE);
  display.fillCircle(cx, cy - 2 * s, 3 * s, SSD1306_WHITE);
  display.fillRect(cx - 5 * s, cy, 10 * s, 2 * s, SSD1306_WHITE);
}

// Crescent moon for clear nights.
void drawMoonIcon(int cx, int cy, int s) {
  display.fillCircle(cx, cy, 3 * s, SSD1306_WHITE);
  display.fillCircle(cx + (s >= 2 ? 2 : 1) * s, cy - s, 2 * s, SSD1306_BLACK);

  display.drawPixel(cx - 3 * s, cy - 4 * s, SSD1306_WHITE);
  display.drawPixel(cx + 4 * s, cy + 3 * s, SSD1306_WHITE);
}

void drawWeatherIcon(int code, int x, int y, int s, bool isDay = true) {
  if (code == 0) {                                   // clear
    if (!isDay) {
      drawMoonIcon(x + 7 * s, y + 6 * s, s);
      return;
    }

    drawSunIcon(x + 7 * s, y + 6 * s, s);
    return;
  }

  if (code <= 2) {                                   // mainly clear / partly cloudy
    if (!isDay) {
      drawMoonIcon(x + 4 * s, y + 4 * s, max(1, s - 1));
      drawCloudIcon(x + 8 * s, y + 7 * s, s);
      return;
    }

    drawSunIcon(x + 4 * s, y + 4 * s, max(1, s - 1));
    drawCloudIcon(x + 8 * s, y + 7 * s, s);
    return;
  }

  if (code == 3) {                                   // overcast
    drawCloudIcon(x + 7 * s, y + 6 * s, s);
    return;
  }

  if (code == 45 || code == 48) {                    // fog
    for (int i = 0; i < 3; i++) {
      display.drawFastHLine(x + 2 * s, y + (4 + i * 3) * s, 10 * s, SSD1306_WHITE);
    }
    return;
  }

  if (code >= 95) {                                  // thunder
    drawCloudIcon(x + 7 * s, y + 5 * s, s);

    int bx = x + 8 * s;
    display.drawLine(bx, y + 8 * s, bx - 2 * s, y + 11 * s, SSD1306_WHITE);
    display.drawLine(bx - 2 * s, y + 11 * s, bx + 1 * s, y + 11 * s, SSD1306_WHITE);
    display.drawLine(bx + 1 * s, y + 11 * s, bx - 1 * s, y + 13 * s, SSD1306_WHITE);
    return;
  }

  if (code >= 71 && code <= 77) {                    // snow
    drawCloudIcon(x + 7 * s, y + 5 * s, s);

    for (int i = 0; i < 3; i++) {
      int sx = x + (3 + i * 3) * s;
      int sy = y + 10 * s;

      display.drawFastHLine(sx - s, sy, 2 * s + 1, SSD1306_WHITE);
      display.drawFastVLine(sx, sy - s, 2 * s + 1, SSD1306_WHITE);
    }
    return;
  }

  // drizzle, rain and showers
  drawCloudIcon(x + 7 * s, y + 5 * s, s);

  for (int i = 0; i < 3; i++) {
    int dx = x + (4 + i * 3) * s;
    display.drawLine(dx, y + 9 * s, dx - s, y + 12 * s, SSD1306_WHITE);
  }
}

// =====================================================
// FACES
// =====================================================

// Rounded-square ("squircle") eyeball, the shape every expression uses.
// ry = half-height, 22 = fully open. The pupil is deliberately oversized
// and glossy: that is what reads as "cute" at this resolution.
void drawCuteEye(int cx, int cy, int pupilX, int pupilY, int ry) {
  if (ry <= 3) {
    drawClosedEye(cx, cy);   // drawClosedEye applies the lean itself
    return;
  }

  cx += faceLeanX;
  cy += faceLeanY;

  const int halfW = 20;
  int radius = min(12, ry);

  display.fillRoundRect(cx - halfW, cy - ry, halfW * 2 + 1, ry * 2 + 1,
                        radius, SSD1306_WHITE);

  int pupilRY = max(2, (9 * ry) / 22);

  int maxPy = max(0, ry - pupilRY - 1);
  int px = constrain(pupilX, -10, 10);
  int py = constrain(pupilY, -maxPy, maxPy);
  py = constrain(py, -7, 7);

  fillEllipse(cx + px, cy + py, 8, pupilRY + 1, SSD1306_BLACK);

  if (ry > 9) {
    // Big glossy highlight plus a tiny catch-light in the lower corner.
    display.fillCircle(cx + px - 3, cy + py - 4, 2, SSD1306_WHITE);
    display.drawPixel(cx + px + 4, cy + py + 3, SSD1306_WHITE);
    display.drawPixel(cx + px + 5, cy + py + 2, SSD1306_WHITE);
  }
}

void drawNormalFace() {
  int px = iround(eyeX);
  int py = iround(eyeY);
  int ry = iround(22.0f * lidOpen);

  // The whole face leans with the tilt (faceLeanX/Y, applied by the
  // helpers); the pupils travel further inside the eyeballs, which is
  // what makes it feel like the head turns toward the lean.
  drawCuteEye(34, 29, px, py, ry);
  drawCuteEye(94, 29, px, py, ry);

  drawCheeks();
  drawCatMouth(64, 49);
}

void drawHappyEye(int cx) {
  cx += faceLeanX;
  drawThickLine(cx - 18, 40 + faceLeanY, cx - 11, 31 + faceLeanY, SSD1306_WHITE, 3);
  drawThickLine(cx - 11, 31 + faceLeanY, cx, 27 + faceLeanY, SSD1306_WHITE, 3);
  drawThickLine(cx, 27 + faceLeanY, cx + 11, 31 + faceLeanY, SSD1306_WHITE, 3);
  drawThickLine(cx + 11, 31 + faceLeanY, cx + 18, 40 + faceLeanY, SSD1306_WHITE, 3);
}

void drawHappyFace() {
  drawHappyEye(34);
  drawHappyEye(94);
  drawCheeks();
  drawSmile();

  // Twinkling corner sparkles, alternating size.
  int r = twinkleR(0);
  drawSparkle(8, 10, r);
  drawSparkle(120, 10, 4 - r);
}

void drawAngryFace() {
  int px = iround(eyeX * 0.5f);
  int py = iround(eyeY * 0.5f);

  drawCuteEye(34, 34, px, py, 18);
  drawCuteEye(94, 34, px, py, 18);

  // Grumpy half-lidded eyes: a black slant cuts each eyelid down toward
  // the nose. Softer and far cuter than brows floating above the eyes.
  drawThickLine(14 + faceLeanX, 21 + faceLeanY, 54 + faceLeanX, 27 + faceLeanY, SSD1306_BLACK, 5);
  drawThickLine(74 + faceLeanX, 27 + faceLeanY, 114 + faceLeanX, 21 + faceLeanY, SSD1306_BLACK, 5);

  // Little fuming puffs, pulsing at the temples.
  int r = 1 + (int)((millis() / 300) & 1);
  drawFume(9, 8, r);
  drawFume(103, 8, r);

  // Pouty frown.
  drawThickLine(57 + faceLeanX, 55 + faceLeanY, 63 + faceLeanX, 51 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(63 + faceLeanX, 51 + faceLeanY, 69 + faceLeanX, 51 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(69 + faceLeanX, 51 + faceLeanY, 75 + faceLeanX, 55 + faceLeanY, SSD1306_WHITE, 2);

  drawCheeks();
}

void drawSurprisedFace() {
  drawCuteEye(34, 31, 0, 0, 23);
  drawCuteEye(94, 31, 0, 0, 23);
  display.drawCircle(64 + faceLeanX, 55 + faceLeanY, 4, SSD1306_WHITE);
  drawCheeks();

  int r = twinkleR(1);
  drawSparkle(9, 7, r);
  drawSparkle(119, 7, 4 - r);
}

void drawSleepyEye(int cx) {
  cx += faceLeanX;
  const int halfW = 20;
  const int top = 16 + faceLeanY;
  const int bottom = 56 + faceLeanY;

  display.fillRoundRect(cx - halfW, top, halfW * 2 + 1, bottom - top + 1,
                        12, SSD1306_WHITE);

  // Droopy eyelid covers the top of the eye.
  display.fillRect(cx - halfW - 1, top - 1, halfW * 2 + 3, 19, SSD1306_BLACK);

  // Only the lower half of the big pupil peeks out.
  fillEllipse(cx, 39 + faceLeanY, 6, 6, SSD1306_BLACK);

  // Thick eyelid edge reads as a sleepy lash line.
  drawThickLine(cx - 19, 33 + faceLeanY, cx + 19, 33 + faceLeanY, SSD1306_WHITE, 3);
}

// Two letters that float up and fade out, offset by half a cycle.
void drawSleepyZs() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  float phase = fmodf(animTime * 0.5f, 1.0f);   // 2 second cycle

  for (int i = 0; i < 2; i++) {
    float p = fmodf(phase + i * 0.5f, 1.0f);

    if (p < 0.85f) {
      display.setCursor(100 + iround(p * 16.0f), 22 - iround(p * 20.0f));
      display.print(i == 0 ? "Z" : "z");
    }
  }
}

void drawSleepyFace() {
  drawSleepyEye(34);
  drawSleepyEye(94);
  drawSleepyZs();
  drawCheeks();
}

void drawHeart(int cx, int cy, float s) {
  cx += faceLeanX;
  cy += faceLeanY;
  int r = iround(6.0f * s);
  int dx = iround(5.0f * s);
  int dy = iround(3.0f * s);
  int w = iround(11.0f * s);
  int h = iround(15.0f * s);

  display.fillCircle(cx - dx, cy - dy, r, SSD1306_WHITE);
  display.fillCircle(cx + dx, cy - dy, r, SSD1306_WHITE);
  display.fillTriangle(cx - w, cy, cx + w, cy, cx, cy + h, SSD1306_WHITE);
}

void drawLoveFace(float pulseAmount, float pulseSpeed) {
  float s = 1.0f + pulseAmount * sinf(animTime * pulseSpeed);

  drawHeart(34, 29, s);
  drawHeart(94, 29, s);
  drawCheeks();
  drawSmile();

  int r = twinkleR(0);
  drawSparkle(8, 10, r);
  drawSparkle(120, 10, 4 - r);
}

void drawCuriousFace() {
  drawNormalFace();

  drawThickLine(19 + faceLeanX, 6 + faceLeanY, 47 + faceLeanX, 3 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(80 + faceLeanX, 5 + faceLeanY, 108 + faceLeanX, 5 + faceLeanY, SSD1306_WHITE, 2);

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(61, 2);
  display.print("?");
}

void drawExcitedFace() {
  drawLoveFace(0.12f, 14.0f);

  // Sparkles that twinkle between two sizes
  int r = ((millis() / 180) % 2) ? 3 : 1;
  drawSparkle(9, 14, r);
  drawSparkle(119, 14, r);
  drawSparkle(18, 4, 4 - r);
  drawSparkle(110, 4, 4 - r);
}

// Held touch: eyes squeeze shut in bliss, blush, and little hearts float up.
void drawPettedFace() {
  drawHappyEye(34);
  drawHappyEye(94);

  drawCheeks();
  drawSmile();

  float pulse = 0.55f + 0.12f * sinf(animTime * 5.0f);
  int bob = iround(2.0f * sinf(animTime * 3.0f));

  // Floating hearts are accessories: compensate for the lean applied
  // inside drawHeart so they stay where they are in screen space.
  drawHeart(10 - faceLeanX, 13 + bob - faceLeanY, pulse);
  drawHeart(118 - faceLeanX, 11 - bob - faceLeanY, pulse);
  drawHeart(64 - faceLeanX, 8 + bob - faceLeanY, 0.33f);
}

void drawDizzyFace() {
  fillEllipse(34 + faceLeanX, 30 + faceLeanY, 19, 21, SSD1306_WHITE);
  fillEllipse(94 + faceLeanX, 30 + faceLeanY, 19, 21, SSD1306_WHITE);

  float phase = animTime * 10.0f;
  drawSpiral(34, 30, phase);
  drawSpiral(94, 30, -phase);   // opposite directions = sillier

  drawStar(12, 12);
  drawStar(116, 12);

  drawCheeks();
  display.drawCircle(64 + faceLeanX, 53 + faceLeanY, 4, SSD1306_WHITE);
}

// =====================================================
// PHASE 1 FACES
// =====================================================

// Right eye winks (closed cheerful arc), left eye tracks normally.
void drawWinkFace() {
  int px = iround(eyeX);
  int py = iround(eyeY);
  int ry = iround(22.0f * lidOpen);

  // Left eye: normal, tracks tilt
  drawCuteEye(34, 29, px, py, ry);

  // Right eye: cheerful closed wink (upward arc)
  drawThickLine(76 + faceLeanX, 32 + faceLeanY, 94 + faceLeanX, 24 + faceLeanY, SSD1306_WHITE, 3);
  drawThickLine(94 + faceLeanX, 24 + faceLeanY, 112 + faceLeanX, 32 + faceLeanY, SSD1306_WHITE, 3);

  drawCheeks();

  // Asymmetric smile (wider on the wink side)
  drawThickLine(52 + faceLeanX, 49 + faceLeanY, 60 + faceLeanX, 54 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(60 + faceLeanX, 54 + faceLeanY, 70 + faceLeanX, 54 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(70 + faceLeanX, 54 + faceLeanY, 78 + faceLeanX, 48 + faceLeanY, SSD1306_WHITE, 2);

  drawSparkle(119, 14, twinkleR(1));
}

// Asymmetric brows, offset pupils, bobbing "?" character.
void drawConfusedFace() {
  int px = iround(eyeX);
  int py = iround(eyeY);

  // Left eye slightly larger, right squinted for a puzzled look.
  drawCuteEye(34, 32, px - 2, py, 18);
  drawCuteEye(94, 32, px + 2, py, 15);

  // One raised skeptical brow, clear of the squinted eye.
  drawThickLine(84 + faceLeanX, 11 + faceLeanY, 108 + faceLeanX, 6 + faceLeanY, SSD1306_WHITE, 2);

  // Animated "?" bobbing up and down
  float bob = sinf(animTime * 4.0f) * 3.0f;
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(118, 4 + iround(bob));
  display.print("?");
  // Squiggly uncertain mouth
  drawThickLine(54 + faceLeanX, 52 + faceLeanY, 60 + faceLeanX, 50 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(60 + faceLeanX, 50 + faceLeanY, 66 + faceLeanX, 53 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(66 + faceLeanX, 53 + faceLeanY, 74 + faceLeanX, 51 + faceLeanY, SSD1306_WHITE, 2);

  drawCheeks();
}

// Sad droopy eyes with animated teardrops and a small frown.
void drawCryingFace() {
  int px = iround(eyeX * 0.3f);
  int py = iround(eyeY * 0.3f);

  // Sad eyes (slightly smaller)
  drawCuteEye(34, 32, px, py, 18);
  drawCuteEye(94, 32, px, py, 18);

  // Animated teardrops: 2 per eye, cycling down
  float tearPhase = fmodf(animTime * 0.8f, 1.0f);

  for (int i = 0; i < 2; i++) {
    float p = fmodf(tearPhase + i * 0.5f, 1.0f);
    int tearY = 48 + iround(p * 16.0f);

    if (tearY < 63) {
      drawTeardrop(28 + i * 12 + faceLeanX, tearY + faceLeanY);    // left eye tears
      drawTeardrop(88 + i * 12 + faceLeanX, tearY + faceLeanY);    // right eye tears
    }
  }

  // Sad frown, wobbling slightly like a held-in sob.
  int q = (int)((millis() / 180) & 1);
  drawThickLine(52 + q + faceLeanX, 55 + faceLeanY, 58 + faceLeanX, 51 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(58 + faceLeanX, 51 + faceLeanY, 70 + faceLeanX, 51 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(70 + faceLeanX, 51 + faceLeanY, 76 - q + faceLeanX, 55 + faceLeanY, SSD1306_WHITE, 2);

  drawCheeks();
}

// Rounder sunglasses with a pulsing glint and a smirk.
void drawCoolFace() {
  // Chunkier, softer lenses read cuter than sharp rectangles.
  for (int x = 14; x <= 74; x += 60) {
    display.fillRoundRect(x + faceLeanX, 19 + faceLeanY, 40, 20, 7, SSD1306_BLACK);
    display.drawRoundRect(x + faceLeanX, 19 + faceLeanY, 40, 20, 7, SSD1306_WHITE);
    display.drawRoundRect(x + 1 + faceLeanX, 20 + faceLeanY, 38, 18, 6, SSD1306_WHITE);
  }

  // Bridge connecting the lenses
  drawThickLine(54 + faceLeanX, 27 + faceLeanY, 74 + faceLeanX, 27 + faceLeanY, SSD1306_WHITE, 2);

  // Temple arms extending to the sides
  drawThickLine(14 + faceLeanX, 27 + faceLeanY, 4 + faceLeanX, 22 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(114 + faceLeanX, 27 + faceLeanY, 124 + faceLeanX, 22 + faceLeanY, SSD1306_WHITE, 2);

  // Glints that pulse so the shades catch the light.
  int g = ((millis() / 260) & 1) ? 2 : 1;
  for (int x = 21; x <= 81; x += 60) {
    display.drawPixel(x + faceLeanX, 24 + faceLeanY, SSD1306_WHITE);
    display.drawPixel(x + 1 + faceLeanX, 25 + faceLeanY, SSD1306_WHITE);
    display.drawPixel(x + 2 + faceLeanX, 24 + faceLeanY, SSD1306_WHITE);
    display.drawFastVLine(x + 1 - g + faceLeanX, 23 + faceLeanY, g + 1, SSD1306_WHITE);
  }

  // Smirk (asymmetric, higher on the right)
  drawThickLine(50 + faceLeanX, 50 + faceLeanY, 60 + faceLeanX, 54 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(60 + faceLeanX, 54 + faceLeanY, 72 + faceLeanX, 52 + faceLeanY, SSD1306_WHITE, 2);

  drawCheeks();
}

// Star-shaped rotating pupils on squircle eyeballs, with twinkling sparkles.
void drawStarstruckFace() {
  // White squircle eyeballs
  display.fillRoundRect(14 + faceLeanX, 7 + faceLeanY, 41, 45, 12, SSD1306_WHITE);
  display.fillRoundRect(74 + faceLeanX, 7 + faceLeanY, 41, 45, 12, SSD1306_WHITE);

  // Rotating star pupils
  float starPhase = animTime * 3.0f;
  drawStarPupil(34, 29, starPhase);
  drawStarPupil(94, 29, -starPhase);  // opposite rotation

  // Highlight dots (like normal eyes)
  display.fillCircle(30 + faceLeanX, 23 + faceLeanY, 2, SSD1306_WHITE);
  display.fillCircle(90 + faceLeanX, 23 + faceLeanY, 2, SSD1306_WHITE);

  // Twinkling corner sparkles
  int sparkleR = twinkleR(0);
  drawSparkle(10, 10, sparkleR);
  drawSparkle(118, 10, 4 - sparkleR);
  drawSparkle(6, 50, 4 - sparkleR);
  drawSparkle(122, 50, sparkleR);

  drawCheeks();
  drawSmile();
}

// =====================================================
// EXPRESSION RENDERING
// =====================================================

// Drops a black slab over the top of a squircle eye, leaving a white lash
// line at the cut. Used by the half-lidded faces below.
void drawLidOverEye(int cx, int cy, int ry, int cover) {
  if (cover <= 0) return;

  cx += faceLeanX;
  cy += faceLeanY;

  display.fillRect(cx - 21, cy - ry - 1, 43, cover + 1, SSD1306_BLACK);
  display.drawFastHLine(cx - 19, cy - ry + cover, 39, SSD1306_WHITE);
}

// Half-lidded stare, flat mouth: "there is nothing to do".
void drawBoredFace() {
  int px = iround(eyeX * 0.6f);
  int py = iround(eyeY * 0.6f);

  drawCuteEye(34, 33, px, py + 2, 20);
  drawCuteEye(94, 33, px, py + 2, 20);
  drawLidOverEye(34, 33, 20, 10);
  drawLidOverEye(94, 33, 20, 10);

  drawThickLine(58 + faceLeanX, 52 + faceLeanY, 70 + faceLeanX, 52 + faceLeanY, SSD1306_WHITE, 2);
  drawCheeks();
}

// Wide sparkly eyes and an open, delighted mouth.
void drawThrilledFace() {
  int px = iround(eyeX);
  int py = iround(eyeY);

  drawCuteEye(34, 27, px, py, 24);
  drawCuteEye(94, 27, px, py, 24);

  display.drawRoundRect(55 + faceLeanX, 44 + faceLeanY, 19, 14, 7, SSD1306_WHITE);
  display.fillCircle(64 + faceLeanX, 55 + faceLeanY, 3, SSD1306_WHITE);

  drawCheeks();

  int r = twinkleR(0);
  drawSparkle(8, 9, r);
  drawSparkle(120, 9, 4 - r);
  drawSparkle(64, 6, ((millis() / 200) & 1) ? 3 : 1);
}

// Narrowed eyes that scan sideways, one raised brow, flat mouth.
void drawSuspiciousFace() {
  int scan = iround(4.0f * sinf(animTime * 2.4f));

  drawCuteEye(34, 31, scan - 2, 0, 15);
  drawCuteEye(94, 31, scan + 2, 0, 17);

  drawThickLine(78 + faceLeanX, 11 + faceLeanY, 108 + faceLeanX, 7 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(56 + faceLeanX, 53 + faceLeanY, 72 + faceLeanX, 50 + faceLeanY, SSD1306_WHITE, 2);

  drawCheeks();
}

// Eyes glance down and away, blush turned up, tiny sweat drop.
void drawShyFace() {
  drawCuteEye(34, 28, -3, 5, 18);
  drawCuteEye(94, 28, 3, 5, 18);

  drawBlush(15, 48);
  drawBlush(19, 51);
  drawBlush(113, 48);
  drawBlush(109, 51);

  drawCatMouth(64, 50);

  int dy = 10 + (int)fmodf(animTime * 5.0f, 8.0f);
  drawTeardrop(120, dy);
  drawSparkle(9, 10, twinkleR(1));
}

// Lopsided lids and a smirk.
void drawSmugFace() {
  int px = iround(eyeX * 0.5f) + 3;

  drawCuteEye(34, 32, px, 1, 18);
  drawCuteEye(94, 32, px, 1, 18);
  drawLidOverEye(34, 32, 18, 5);
  drawLidOverEye(94, 32, 18, 7);

  drawThickLine(52 + faceLeanX, 51 + faceLeanY, 61 + faceLeanX, 55 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(61 + faceLeanX, 55 + faceLeanY, 74 + faceLeanX, 49 + faceLeanY, SSD1306_WHITE, 2);

  drawCheeks();
  drawSparkle(119, 14, twinkleR(0));
}

// Darting eyes, worried brows and a wavy mouth.
void drawAnxiousFace() {
  int scan = iround(3.0f * sinf(animTime * 3.2f));

  drawCuteEye(34, 31, scan, 1, 17);
  drawCuteEye(94, 31, scan, 1, 17);

  drawThickLine(20 + faceLeanX, 13 + faceLeanY, 48 + faceLeanX, 9 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(80 + faceLeanX, 9 + faceLeanY, 108 + faceLeanX, 13 + faceLeanY, SSD1306_WHITE, 2);

  drawThickLine(54 + faceLeanX, 53 + faceLeanY, 60 + faceLeanX, 50 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(60 + faceLeanX, 50 + faceLeanY, 66 + faceLeanX, 53 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(66 + faceLeanX, 53 + faceLeanY, 74 + faceLeanX, 50 + faceLeanY, SSD1306_WHITE, 2);

  int dy = 12 + (int)fmodf(animTime * 4.5f, 9.0f);
  drawTeardrop(118, dy);
  drawCheeks();
}

// Soft closed eyes and a contented sigh.
void drawRelievedFace() {
  drawThickLine(15 + faceLeanX, 31 + faceLeanY, 34 + faceLeanX, 36 + faceLeanY, SSD1306_WHITE, 3);
  drawThickLine(34 + faceLeanX, 36 + faceLeanY, 53 + faceLeanX, 31 + faceLeanY, SSD1306_WHITE, 3);
  drawThickLine(75 + faceLeanX, 31 + faceLeanY, 94 + faceLeanX, 36 + faceLeanY, SSD1306_WHITE, 3);
  drawThickLine(94 + faceLeanX, 36 + faceLeanY, 113 + faceLeanX, 31 + faceLeanY, SSD1306_WHITE, 3);

  drawCheeks();
  drawCatMouth(64, 50);

  float p = fmodf(animTime * 0.6f, 1.0f);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(96 + iround(p * 8.0f), 18 - iround(p * 10.0f));
  display.print("~");

  drawSparkle(10, 12, twinkleR(1));
}

// Happy eyes plus a tiny crown.
void drawProudFace() {
  drawHappyEye(34);
  drawHappyEye(94);
  drawCheeks();
  drawSmile();

  drawThickLine(52 + faceLeanX, 9 + faceLeanY, 56 + faceLeanX, 4 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(56 + faceLeanX, 4 + faceLeanY, 60 + faceLeanX, 9 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(60 + faceLeanX, 9 + faceLeanY, 64 + faceLeanX, 4 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(64 + faceLeanX, 4 + faceLeanY, 68 + faceLeanX, 9 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(68 + faceLeanX, 9 + faceLeanY, 72 + faceLeanX, 4 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(72 + faceLeanX, 4 + faceLeanY, 76 + faceLeanX, 9 + faceLeanY, SSD1306_WHITE, 2);
  display.drawFastHLine(52 + faceLeanX, 9 + faceLeanY, 25, SSD1306_WHITE);

  int r = twinkleR(0);
  drawSparkle(9, 12, r);
  drawSparkle(119, 12, 4 - r);
}

// Open eyes, smile and a tongue poking out.
void drawPlayfulFace() {
  int px = iround(eyeX);
  int py = iround(eyeY);

  drawCuteEye(34, 29, px, py, 22);
  drawCuteEye(94, 29, px, py, 22);

  drawCheeks();
  drawSmile();

  int wig = (int)((millis() / 240) & 1);
  display.fillRoundRect(60 + wig + faceLeanX, 53 + faceLeanY, 9, 7, 3, SSD1306_WHITE);
  display.fillRect(63 + wig + faceLeanX, 56 + faceLeanY, 3, 2, SSD1306_BLACK);

  int r = twinkleR(1);
  drawSparkle(8, 9, r);
  drawSparkle(120, 9, 4 - r);
}

// Softer version of Angry: heavy lids, small pout, one puff.
void drawGrumpyFace() {
  int px = iround(eyeX * 0.4f);

  drawCuteEye(34, 34, px, 1, 17);
  drawCuteEye(94, 34, px, 1, 17);
  drawLidOverEye(34, 34, 17, 6);
  drawLidOverEye(94, 34, 17, 6);

  drawThickLine(57 + faceLeanX, 54 + faceLeanY, 63 + faceLeanX, 51 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(63 + faceLeanX, 51 + faceLeanY, 71 + faceLeanX, 54 + faceLeanY, SSD1306_WHITE, 2);

  drawCheeks();
  drawFume(112, 9, ((millis() / 320) & 1) ? 2 : 1);
}

// Big eyes looking up, tiny sparkles.
void drawHopefulFace() {
  drawCuteEye(34, 30, 0, -4, 22);
  drawCuteEye(94, 30, 0, -4, 22);

  drawThickLine(56 + faceLeanX, 51 + faceLeanY, 64 + faceLeanX, 55 + faceLeanY, SSD1306_WHITE, 2);
  drawThickLine(64 + faceLeanX, 55 + faceLeanY, 72 + faceLeanX, 51 + faceLeanY, SSD1306_WHITE, 2);
  drawCheeks();

  int r = twinkleR(0);
  drawSparkle(8, 10, r);
  drawSparkle(120, 10, 4 - r);
  drawSparkle(64, 7, ((millis() / 240) & 1) ? 3 : 1);
}

void drawCurrentExpression() {
  display.clearDisplay();

  // Whole-face lean: a clamped fraction of the smoothed eye offset,
  // applied by the face helpers. The clamp keeps even the widest
  // feature (right eye ends at x=115, left starts at x=14) on screen.
  faceLeanX = constrain(iround(eyeX * 0.55f), -6, 6);
  faceLeanY = constrain(iround(eyeY * 0.45f), -3, 3);

  switch (currentReaction) {
    case CURIOUS_REACTION: drawCuriousFace(); break;
    case EXCITED_REACTION: drawExcitedFace(); break;
    case PETTED_REACTION:  drawPettedFace();  break;

    default:
      // During an expression change the eyes close first. Non-"normal"
      // faces can't shrink their lids, so they show a closed-eye pose.
      if (currentExpression != NORMAL_EYES &&
          currentExpression != WINK_EYES &&
          lidOpen < 0.25f) {
        drawClosedEye(34, 29);
        drawClosedEye(94, 29);
      } else {
        switch (currentExpression) {
          case NORMAL_EYES:     drawNormalFace();          break;
          case HAPPY_EYES:      drawHappyFace();           break;
          case ANGRY_EYES:      drawAngryFace();           break;
          case SURPRISED_EYES:  drawSurprisedFace();       break;
          case SLEEPY_EYES:     drawSleepyFace();          break;
          case LOVE_EYES:       drawLoveFace(0.08f, 6.0f); break;
          case WINK_EYES:       drawWinkFace();            break;
          case CONFUSED_EYES:   drawConfusedFace();        break;
          case CRYING_EYES:     drawCryingFace();          break;
          case COOL_EYES:       drawCoolFace();            break;
          case STARSTRUCK_EYES: drawStarstruckFace();      break;
          case BORED_EYES:      drawBoredFace();           break;
          case EXCITED_EYES:    drawThrilledFace();        break;
          case SUSPICIOUS_EYES: drawSuspiciousFace();      break;
          case DIZZY_EYES:      drawDizzyFace();           break;
          case SHY_EYES:        drawShyFace();             break;
          case SMUG_EYES:       drawSmugFace();            break;
          case ANXIOUS_EYES:    drawAnxiousFace();         break;
          case RELIEVED_EYES:   drawRelievedFace();        break;
          case PROUD_EYES:      drawProudFace();           break;
          case CURIOUS_EYES:    drawCuriousFace();         break;
          case PLAYFUL_EYES:    drawPlayfulFace();         break;
          case GRUMPY_EYES:     drawGrumpyFace();          break;
          case HOPEFUL_EYES:    drawHopefulFace();         break;
          default: break;
        }
      }
      break;
  }

  finishRender();
}

// =====================================================
// MPU LOW-LEVEL COMMUNICATION
// =====================================================

bool mpuWriteRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool mpuReadRegister(uint8_t reg, uint8_t &value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)1) != 1) return false;

  value = Wire.read();
  return true;
}

// One burst read: accel(6) + temp(2) + gyro(6) = 14 consecutive bytes.
// One transaction instead of seven, and all values come from the
// same sample instant.
bool readMPUData() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(MPU_ACCEL_XOUT_H);

  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)14) != 14) {
    while (Wire.available()) Wire.read();
    return false;
  }

  auto read16 = []() -> int16_t {
    uint8_t hi = Wire.read();
    uint8_t lo = Wire.read();
    return (int16_t)(((uint16_t)hi << 8) | lo);
  };

  rawAX = read16();
  rawAY = read16();
  rawAZ = read16();
  rawTemperature = read16();
  rawGX = read16();
  rawGY = read16();
  rawGZ = read16();

  return true;
}

// Register setup, separated from detection so it can be re-run when
// the bus recovers from a glitch.
bool configureMPU() {
  if (!mpuWriteRegister(MPU_PWR_MGMT_1, 0x00)) return false;   // wake up
  delay(100);

  if (!mpuWriteRegister(MPU_SMPLRT_DIV, 0x04)) return false;
  if (!mpuWriteRegister(MPU_CONFIG, 0x04)) return false;        // low-pass filter
  if (!mpuWriteRegister(MPU_GYRO_CONFIG, 0x08)) return false;   // +/-500 dps
  if (!mpuWriteRegister(MPU_ACCEL_CONFIG, 0x10)) return false;  // +/-8 g

  // Some clones acknowledge the write but keep the +/-2 g range. Report what
  // actually stuck so a mismatch is visible in the boot log.
  uint8_t accelCfg = 0;
  if (mpuReadRegister(MPU_ACCEL_CONFIG, accelCfg)) {
    Serial.print("ACCEL_CONFIG: 0x");
    Serial.println(accelCfg, HEX);
  }

  delay(100);
  return readMPUData();
}

bool initMPU6050() {
  Serial.println();
  Serial.println("MOTION SENSOR INITIALIZATION");

  for (int attempt = 1; attempt <= 5; attempt++) {
    Serial.print("Attempt: ");
    Serial.println(attempt);

    Wire.beginTransmission(MPU_ADDR);
    byte error = Wire.endTransmission();

    if (error != 0) {
      Serial.print("I2C error: ");
      Serial.println(error);
      delay(300);
      continue;
    }

    uint8_t identity = 0;

    if (!mpuReadRegister(MPU_WHO_AM_I, identity)) {
      Serial.println("WHO_AM_I read failed");
      delay(300);
      continue;
    }

    Serial.print("WHO_AM_I: 0x");
    Serial.println(identity, HEX);

    if (identity == 0x68) {
      imuName = "MPU6050";
    } else if (identity == 0x70) {
      imuName = "MPU6500";
    } else if (identity == 0x71) {
      imuName = "MPU9250";
    } else {
      Serial.println("Unsupported sensor identity");
      delay(300);
      continue;
    }

    imuIdentity = identity;

    if (!configureMPU()) {
      Serial.println("Sensor configuration failed");
      delay(300);
      continue;
    }

    Serial.print(imuName);
    Serial.println(" INITIALIZED SUCCESSFULLY");
    return true;
  }

  Serial.println("SENSOR INITIALIZATION FAILED");
  return false;
}

// Keep the module still! Retries up to 3 times if it detects movement.
bool calibrateMPU() {
  const int samples = 120;

  Serial.println();
  Serial.println("CALIBRATING MOTION SENSOR - keep device stationary");

  for (int attempt = 1; attempt <= 3; attempt++) {
    float sumGX = 0, sumGY = 0, sumGZ = 0;
    float sumAX = 0, sumAY = 0, sumAZ = 0;
    int validSamples = 0;

    int gMin[3] = {32767, 32767, 32767};
    int gMax[3] = {-32768, -32768, -32768};

    // Collect good samples. A bus glitch can return an all-zero burst; skip
    // those instead of averaging them into the baseline and gyro bias.
    for (int i = 0; i < samples * 4 && validSamples < samples; i++) {
      if (readMPUData()) {
        float m = sqrtf((float)rawAX * rawAX +
                        (float)rawAY * rawAY +
                        (float)rawAZ * rawAZ);

        if (m >= 1000.0f && m <= 40000.0f) {
          sumAX += rawAX;  sumAY += rawAY;  sumAZ += rawAZ;
          sumGX += rawGX;  sumGY += rawGY;  sumGZ += rawGZ;

          int g[3] = {rawGX, rawGY, rawGZ};
          for (int k = 0; k < 3; k++) {
            if (g[k] < gMin[k]) gMin[k] = g[k];
            if (g[k] > gMax[k]) gMax[k] = g[k];
          }

          validSamples++;
        }
      }
      delay(10);
    }

    if (validSamples < 80) {
      Serial.println("Not enough valid samples");
      continue;
    }

    bool steady = true;
    for (int k = 0; k < 3; k++) {
      if (gMax[k] - gMin[k] > 400) steady = false;   // ~6 deg/s of wobble
    }

    if (!steady && attempt < 3) {
      Serial.println("Device moved during calibration, retrying...");
      continue;
    }

    gyroBiasX = (sumGX / validSamples) / GYRO_SENS;
    gyroBiasY = (sumGY / validSamples) / GYRO_SENS;
    gyroBiasZ = (sumGZ / validSamples) / GYRO_SENS;

    float avgAX = sumAX / validSamples;
    float avgAY = sumAY / validSamples;
    float avgAZ = sumAZ / validSamples;

    // At rest the acceleration vector is exactly 1 g, whatever range the
    // module really uses. Use that to learn its LSB-per-g scale.
    float restLsb = sqrtf(avgAX * avgAX + avgAY * avgAY + avgAZ * avgAZ);
    if (restLsb > 1000.0f) {
      accelLsbPerG = restLsb;

      Serial.print("Accel scale: ");
      Serial.print(accelLsbPerG, 0);
      Serial.println(" LSB/g");
    }

    baselineRoll = atan2f(avgAY, avgAZ) * RAD_TO_DEG_F;
    baselinePitch = atan2f(-avgAX, sqrtf(avgAY * avgAY + avgAZ * avgAZ)) * RAD_TO_DEG_F;

    filteredRoll = baselineRoll;
    filteredPitch = baselinePitch;
    tiltRoll = 0;
    tiltPitch = 0;

    lastMotionMicros = micros();

    Serial.println("Calibration complete!");
    Serial.print("Gyro bias X/Y/Z: ");
    Serial.print(gyroBiasX, 2); Serial.print(" ");
    Serial.print(gyroBiasY, 2); Serial.print(" ");
    Serial.println(gyroBiasZ, 2);

    return true;
  }

  Serial.println("Calibration failed");
  return false;
}

// =====================================================
// REACTIONS
// =====================================================

void scheduleNextBlink(unsigned long now) {
  nextBlinkAt = now + random(2200, 5500);
}

void setReaction(MotionReaction r, unsigned long duration) {
  unsigned long now = millis();

  currentReaction = r;
  reactionUntil = now + duration;

  // A reaction cancels any blink in progress; a pending expression
  // change is applied immediately so it is not lost.
  blinkState = BLINK_IDLE;
  lidOpen = 1.0f;
  doubleBlinkPending = false;

  if (expressionChangePending) {
    currentExpression = pendingExpression;
    expressionChangePending = false;
  }

  scheduleNextBlink(now);
  eyesDirty = true;
}

void triggerShake() {
  // A button press or a knock on the desk also registers as a shake, so this
  // must never move the user to another page: the face is only visible on the
  // eyes page anyway. Reacting there and ignoring it elsewhere keeps pressing
  // a button from bouncing you back to the home screen.
  if (currentPage != EYES_PAGE) {
    Serial.println("shake ignored (not on eyes page)");
    return;
  }

  // Do not interrupt a petting session with a shake reaction.
  if (currentReaction == PETTED_REACTION) return;

  setReaction(EXCITED_REACTION, 1800);
  Serial.println("SHAKE DETECTED - EXCITED!");
}

void triggerTiltReaction() {
  if (currentPage != EYES_PAGE ||
      currentReaction == EXCITED_REACTION ||
      currentReaction == PETTED_REACTION) {
    return;
  }

  setReaction(CURIOUS_REACTION, 1200);
  Serial.println("CURIOUS TILT DETECTED");
}

// =====================================================
// MOTION UPDATE (complementary filter)
// =====================================================

void handleImuFailure() {
  motionValid = false;
  targetEyeX = 0;
  targetEyeY = 0;

  // ~50 failed reads in a row (about a second): the I2C bus is probably
  // stuck (loose jumper wire?). Restart it and reconfigure the sensor.
  if (++imuFailCount < 50) return;

  imuFailCount = 0;

  Wire.end();
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(I2C_CLOCK_HZ);

  if (configureMPU()) {
    lastMotionMicros = micros();
    Serial.println("IMU recovered");
  }
}

void updateMotion(unsigned long now) {
  if (!mpuAvailable) return;
  if (elapsed(now, lastMotionRead) < MOTION_INTERVAL_MS) return;

  lastMotionRead = now;

  if (!readMPUData()) {
    handleImuFailure();
    return;
  }

  imuFailCount = 0;
  motionValid = true;

  // Gyro first: it is independent of the accelerometer range, and it is the
  // honest signal for "is the device actually moving?".
  gyroX = rawGX / GYRO_SENS - gyroBiasX;
  gyroY = rawGY / GYRO_SENS - gyroBiasY;
  gyroZ = rawGZ / GYRO_SENS - gyroBiasZ;

  float gyroMagnitude = sqrtf(gyroX * gyroX + gyroY * gyroY + gyroZ * gyroZ);

  // A bus glitch can deliver an all-zero burst. Drop it instead of letting it
  // kick the angles and the shake detector.
  float rawMagnitude = sqrtf((float)rawAX * rawAX +
                             (float)rawAY * rawAY +
                             (float)rawAZ * rawAZ);
  if (rawMagnitude < 1000.0f) return;

  // Learn the accelerometer's real LSB-per-g from the resting 1 g vector.
  // Some modules fall back to their default range after the radio starts and
  // a boot-time value then goes stale. Adapt while still; snap on a range jump.
  if (gyroMagnitude < 12.0f) {
    float ratio = rawMagnitude / accelLsbPerG;

    if (ratio > 2.5f || ratio < 0.4f) {
      accelLsbPerG = rawMagnitude;
      Serial.print("Accel range re-learned: ");
      Serial.print(accelLsbPerG, 0);
      Serial.println(" LSB/g");
    } else {
      accelLsbPerG += 0.02f * (rawMagnitude - accelLsbPerG);
    }
  }

  accelX = (rawAX / accelLsbPerG) * GRAVITY;
  accelY = (rawAY / accelLsbPerG) * GRAVITY;
  accelZ = (rawAZ / accelLsbPerG) * GRAVITY;

  // MPU6050 and MPU6500/9250 use different temperature formulas
  if (imuIdentity == 0x68) {
    sensorTemperature = (rawTemperature / 340.0f) + 36.53f;
  } else {
    sensorTemperature = (rawTemperature / 333.87f) + 21.0f;
  }

  roll = atan2f(accelY, accelZ) * RAD_TO_DEG_F;
  pitch = atan2f(-accelX, sqrtf(accelY * accelY + accelZ * accelZ)) * RAD_TO_DEG_F;

  unsigned long nowMicros = micros();
  float dt = (nowMicros - lastMotionMicros) / 1000000.0f;
  lastMotionMicros = nowMicros;
  dt = constrain(dt, 0.001f, 0.10f);

  float accelerationMagnitude = sqrtf(accelX * accelX + accelY * accelY + accelZ * accelZ);
  float dynamicAcceleration = fabsf(accelerationMagnitude - GRAVITY);

  // Face tilt comes from the accelerometer only, smoothed over ~0.2 s. The
  // gyro on this module throws occasional single-sample spikes, and letting
  // those into the angle filter yanked the eyes off-centre. It now only
  // drives shake / spin detection.
  float dRoll = constrain(angleDifference(roll, filteredRoll), -12.0f, 12.0f);
  float dPitch = constrain(angleDifference(pitch, filteredPitch), -12.0f, 12.0f);

  float follow = constrain(dt * 6.0f, 0.05f, 0.30f);

  filteredRoll = wrap180(filteredRoll + follow * dRoll);
  filteredPitch = wrap180(filteredPitch + follow * dPitch);

  tiltRoll = angleDifference(filteredRoll, baselineRoll);
  tiltPitch = angleDifference(filteredPitch, baselinePitch);

  // Eye following (small deadband stops jitter from sensor noise)
  targetEyeX = constrain(deadband(tiltRoll, 1.5f) * TILT_TO_EYE_X, -11.0f, 11.0f);
  targetEyeY = constrain(deadband(tiltPitch, 1.5f) * TILT_TO_EYE_Y, -7.0f, 7.0f);

  // Picking the device up or nudging it counts as activity
  if (gyroMagnitude > 40.0f || dynamicAcceleration > 1.5f) {
    registerActivity(now);
  }

  // Shake detection. It needs a strong jolt in both the accelerometer and
  // the gyro for several consecutive samples (~120 ms). A button click is a
  // single-sample spike, so this keeps a tap from painting the excited face
  // while still reacting to a real shake.
  bool shaking = dynamicAcceleration > 8.0f && gyroMagnitude > 60.0f;

  if (shaking) {
    if (shakeSamples < 6) shakeSamples++;
  } else {
    if (shakeSamples > 0) shakeSamples--;
  }

  if (shakeSamples >= 3 && elapsed(now, lastShakeTime) >= SHAKE_COOLDOWN_MS) {
    shakeSamples = 0;
    lastShakeTime = now;
    triggerShake();
  }

  // Large tilt -> curious
  float totalTilt = max(fabsf(tiltRoll), fabsf(tiltPitch));

  if (totalTilt < 12.0f) tiltReactionLatched = false;

  if (totalTilt > 28.0f && !tiltReactionLatched && currentPage == EYES_PAGE) {
    tiltReactionLatched = true;
    triggerTiltReaction();
  }
}

// =====================================================
// EYE ANIMATION
// =====================================================

bool blinkAllowed() {
  return currentReaction == NO_REACTION &&
         currentExpression == NORMAL_EYES &&
         !autoSleeping;
}

void startBlink(unsigned long now) {
  blinkState = BLINK_CLOSING;
  blinkStateStart = now;
}

// Expression changes hide behind a blink: eyes close, the face is
// swapped while they are shut, then they open on the new face.
void requestExpression(Expression e) {
  lastFaceRequestAt = millis();

  if (!expressionChangePending && e == currentExpression) return;

  pendingExpression = e;
  expressionChangePending = true;

  if (blinkState == BLINK_IDLE) startBlink(millis());
}

void updateBlink(unsigned long now) {
  float t;

  switch (blinkState) {
    case BLINK_IDLE:
      lidOpen = 1.0f;

      if (reached(now, nextBlinkAt)) {
        if (blinkAllowed()) {
          doubleBlinkPending = (random(100) < 18);
          startBlink(now);
        } else {
          scheduleNextBlink(now);
        }
      }
      break;

    case BLINK_CLOSING:
      t = (float)elapsed(now, blinkStateStart) / BLINK_CLOSE_MS;

      if (t >= 1.0f) {
        lidOpen = 0.0f;

        if (expressionChangePending) {
          currentExpression = pendingExpression;
          expressionChangePending = false;
          eyesDirty = true;
        }

        blinkState = BLINK_OPENING;
        blinkStateStart = now;
      } else {
        lidOpen = 1.0f - easeInQuad(t);   // starts slow, ends fast
      }
      break;

    case BLINK_OPENING:
      t = (float)elapsed(now, blinkStateStart) / BLINK_OPEN_MS;

      if (t >= 1.0f) {
        lidOpen = 1.0f;

        if (expressionChangePending || doubleBlinkPending) {
          doubleBlinkPending = false;
          startBlink(now);
        } else {
          blinkState = BLINK_IDLE;
          scheduleNextBlink(now);
        }
      } else {
        lidOpen = easeOutQuad(t);         // starts fast, ends slow
      }
      break;
  }
}

void updateIdleLook(unsigned long now) {
  bool sensorNearNeutral = fabsf(tiltRoll) < 3.0f && fabsf(tiltPitch) < 3.0f;

  if (sensorNearNeutral && currentReaction == NO_REACTION) {

    if (reached(now, nextIdleLook)) {
      idleLookX = random(-4, 5);
      idleLookY = random(-3, 4);
      idleLookUntil = now + random(450, 850);
      nextIdleLook = now + random(2500, 5000);
    }

    if (reached(now, idleLookUntil)) {
      idleLookX = 0;
      idleLookY = 0;
    }

  } else {
    idleLookX = 0;
    idleLookY = 0;
  }
}

bool isAnimatedFace() {
  if (currentReaction == EXCITED_REACTION || currentReaction == PETTED_REACTION) return true;
  if (currentReaction != NO_REACTION) return false;

  // Every decorated expression has gentle motion now: twinkling sparkles,
  // floating hearts, tears, fumes or orbiting star pupils.
  return lidOpen >= 0.25f &&
         (currentExpression == HAPPY_EYES ||
          currentExpression == ANGRY_EYES ||
          currentExpression == SURPRISED_EYES ||
          currentExpression == SLEEPY_EYES ||
          currentExpression == LOVE_EYES ||
          currentExpression == CONFUSED_EYES ||
          currentExpression == CRYING_EYES ||
          currentExpression == COOL_EYES ||
          currentExpression == STARSTRUCK_EYES ||
          currentExpression == EXCITED_EYES ||
          currentExpression == SUSPICIOUS_EYES ||
          currentExpression == DIZZY_EYES ||
          currentExpression == SHY_EYES ||
          currentExpression == SMUG_EYES ||
          currentExpression == ANXIOUS_EYES ||
          currentExpression == RELIEVED_EYES ||
          currentExpression == PROUD_EYES ||
          currentExpression == CURIOUS_EYES ||
          currentExpression == PLAYFUL_EYES ||
          currentExpression == GRUMPY_EYES ||
          currentExpression == HOPEFUL_EYES);
}

// A tiny "fingerprint" of what the current face looks like. If it
// hasn't changed since the last frame we skip the (slow) OLED transfer.
void computeRenderKey(int &kx, int &ky, int &kl) {
  bool reacting = currentReaction != NO_REACTION;

  bool follows = reacting
    ? (currentReaction == CURIOUS_REACTION)
    : (currentExpression == NORMAL_EYES ||
       currentExpression == ANGRY_EYES ||
       currentExpression == WINK_EYES ||
       currentExpression == CRYING_EYES);

  kx = follows ? iround(eyeX) : 0;
  ky = follows ? iround(eyeY) : 0;

  if (reacting) {
    kl = 1;
  } else if (currentExpression == NORMAL_EYES ||
             currentExpression == WINK_EYES ||
             currentExpression == CONFUSED_EYES) {
    kl = iround(22.0f * lidOpen);
  } else {
    kl = (lidOpen < 0.25f) ? 0 : 1;
  }
}

void updateEyes(unsigned long now) {
  // During a wipe, replay the captured page instead of re-rendering it.
  if (transitionActive && renderTransitionFast(now)) {
    lastEyeFrame = now;
    return;
  }

  // Real elapsed time since the previous call. Physics uses this, so the
  // motion looks the same no matter how long the loop takes.
  unsigned long nowUs = micros();
  float dt = (nowUs - lastAnimMicros) / 1000000.0f;
  lastAnimMicros = nowUs;
  dt = constrain(dt, 0.0005f, 0.05f);

  animTime = (now % 60000UL) / 1000.0f;

  if (currentReaction != NO_REACTION && reached(now, reactionUntil)) {
    currentReaction = NO_REACTION;
    eyesDirty = true;
    scheduleNextBlink(now);
  }

  updateIdleLook(now);

  float desiredX = constrain(targetEyeX + idleLookX, -12.0f, 12.0f);
  float desiredY = constrain(targetEyeY + idleLookY, -8.0f, 8.0f);

  // Damped spring: acceleration = K*(target - position) - C*velocity
  eyeVelX += (SPRING_K * (desiredX - eyeX) - SPRING_C * eyeVelX) * dt;
  eyeVelY += (SPRING_K * (desiredY - eyeY) - SPRING_C * eyeVelY) * dt;
  eyeX += eyeVelX * dt;
  eyeY += eyeVelY * dt;

  updateBlink(now);

  int kx, ky, kl;
  computeRenderKey(kx, ky, kl);

  if (kx != drawnKx || ky != drawnKy || kl != drawnKl) eyesDirty = true;

  bool animated = isAnimatedFace();
  if (animated) eyesDirty = true;

  // Force redraws during page transitions
  if (transitionActive) eyesDirty = true;

  // Animated faces always run at the full frame rate. There is no idle
  // easing: the expression stays just as lively after a few quiet seconds as
  // it is right after an interaction.
  unsigned long minInterval = animated ? ANIMATED_FRAME_MS : EYE_FRAME_MS;

  if (eyesDirty && elapsed(now, lastEyeFrame) >= minInterval) {
    lastEyeFrame = now;

    drawCurrentExpression();

    drawnKx = kx;
    drawnKy = ky;
    drawnKl = kl;
    eyesDirty = false;
  }
}

// =====================================================
// WIFI  (multi-network, NVS storage + always-on setup portal)
// =====================================================

bool wifiConfigured() {
  return wifiNetCount > 0;
}

// ----- NVS storage ("wifi" namespace) -----
void wifiSaveNets() {
  prefs.begin("wifi", false);
  prefs.putUChar("n", wifiNetCount);
  prefs.putUChar("last", (uint8_t)(wifiLastGood < 0 ? 0 : wifiLastGood));
  prefs.putBool("seeded", true);

  for (uint8_t i = 0; i < wifiNetCount; i++) {
    char k[8];
    snprintf(k, sizeof(k), "s%u", i);
    prefs.putString(k, wifiNets[i].ssid);
    snprintf(k, sizeof(k), "p%u", i);
    prefs.putString(k, wifiNets[i].pass);
  }

  prefs.end();
}

void wifiLoadNets() {
  prefs.begin("wifi", true);
  wifiNetCount = prefs.getUChar("n", 0);
  wifiLastGood = (int8_t)prefs.getUChar("last", 0);
  bool seeded = prefs.getBool("seeded", false);

  if (wifiNetCount > WIFI_MAX_NETS) wifiNetCount = WIFI_MAX_NETS;

  for (uint8_t i = 0; i < wifiNetCount; i++) {
    char k[8];
    snprintf(k, sizeof(k), "s%u", i);
    String s = prefs.getString(k, "");
    strlcpy(wifiNets[i].ssid, s.c_str(), sizeof(wifiNets[i].ssid));

    snprintf(k, sizeof(k), "p%u", i);
    String p = prefs.getString(k, "");
    strlcpy(wifiNets[i].pass, p.c_str(), sizeof(wifiNets[i].pass));
  }

  prefs.end();

  // First boot after flashing (or after a factory reset): seed with the
  // network compiled into the sketch so an existing setup keeps working.
  if (wifiNetCount == 0 && !seeded && WIFI_SSID[0] != '\0') {
    strlcpy(wifiNets[0].ssid, WIFI_SSID, sizeof(wifiNets[0].ssid));
    strlcpy(wifiNets[0].pass, WIFI_PASSWORD, sizeof(wifiNets[0].pass));
    wifiNetCount = 1;
    wifiLastGood = 0;
    wifiSaveNets();
  }

  if (wifiLastGood < 0 || wifiLastGood >= (int8_t)wifiNetCount) wifiLastGood = 0;
}

int8_t wifiAddNet(const char* ssid, const char* pass) {
  if (!ssid || !ssid[0]) return -1;

  int8_t idx = -1;

  // Same SSID? Just update its password.
  for (uint8_t i = 0; i < wifiNetCount; i++) {
    if (strcmp(wifiNets[i].ssid, ssid) == 0) {
      strlcpy(wifiNets[i].pass, pass ? pass : "", sizeof(wifiNets[i].pass));
      idx = (int8_t)i;
      break;
    }
  }

  if (idx < 0) {
    // Full? Drop the oldest entry.
    if (wifiNetCount >= WIFI_MAX_NETS) {
      for (uint8_t i = 1; i < WIFI_MAX_NETS; i++) wifiNets[i - 1] = wifiNets[i];
      wifiNetCount = WIFI_MAX_NETS - 1;
    }

    idx = (int8_t)wifiNetCount;
    strlcpy(wifiNets[idx].ssid, ssid, sizeof(wifiNets[idx].ssid));
    strlcpy(wifiNets[idx].pass, pass ? pass : "", sizeof(wifiNets[idx].pass));
    wifiNetCount++;
  }

  // Saving a network means "use this one": put it first so the next boot
  // actually tries it instead of silently staying on the previous network.
  if (idx > 0) {
    WifiNet tmp = wifiNets[idx];
    for (int8_t i = idx; i > 0; i--) wifiNets[i] = wifiNets[i - 1];
    wifiNets[0] = tmp;
  }
  wifiLastGood = 0;

  wifiSaveNets();
  return 0;
}

// Move a saved network to the front and make it the preferred one. The caller
// restarts so the connection is made on a clean radio (a live switch on this
// core can leave the station unable to scan until reboot).
int8_t wifiMoveNetToFront(uint8_t index) {
  if (index >= wifiNetCount) return -1;

  if (index > 0) {
    WifiNet tmp = wifiNets[index];
    for (uint8_t i = index; i > 0; i--) wifiNets[i] = wifiNets[i - 1];
    wifiNets[0] = tmp;
  }

  wifiLastGood = 0;
  wifiSaveNets();
  return 0;
}

void wifiClearNets() {
  prefs.begin("wifi", false);
  prefs.clear();
  prefs.putBool("seeded", true);   // don't re-seed from the compiled-in default
  prefs.end();

  wifiNetCount = 0;
  wifiLastGood = -1;
  wifiSkipSta = true;
}

// ----- setup portal (SoftAP + captive DNS, only while switched on) -----
void wifiBuildApPass() {
  uint64_t chip = ESP.getEfuseMac();
  snprintf(wifiApPass, sizeof(wifiApPass), "cute-%04x", (unsigned)(chip & 0xFFFF));
}

void wifiStartAP() {
  if (wifiApActive) return;

  if (wifiApPass[0] == '\0') wifiBuildApPass();

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(WIFI_SETUP_AP_SSID, wifiApPass);
  wifiApActive = true;
  wifiApUntil = millis() + WIFI_AP_ON_MS;

  if (!dnsStarted) {
    dnsServer.start(53, "*", WiFi.softAPIP());
    dnsStarted = true;
  }

  Serial.print("Setup portal: http://");
  Serial.print(WiFi.softAPIP());
  Serial.print("  AP \"");
  Serial.print(WIFI_SETUP_AP_SSID);
  Serial.print("\"  password: ");
  Serial.println(wifiApPass);
}

void wifiStopAP() {
  if (!wifiApActive) return;

  dnsServer.stop();
  dnsStarted = false;

  WiFi.softAPdisconnect(true);
  wifiApActive = false;
  WiFi.mode(WIFI_STA);

  Serial.println("Setup portal off (power saving)");
  screenDirty = true;
}

// ----- connection state machine -----
// Records why the stack dropped a connection so a failed attempt can be
// told apart from a wrong password or an unseen network.
void onWifiEvent(WiFiEvent_t ev, WiFiEventInfo_t info) {
  if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    uint8_t reason = (uint8_t)info.wifi_sta_disconnected.reason;
    wifiLastReason = reason;
    Serial.print("WiFi event: disconnected, reason ");
    Serial.print(reason);
    Serial.print(" (");
    Serial.print(WiFi.disconnectReasonName((wifi_err_reason_t)reason));
    Serial.println(")");
  } else if (ev == ARDUINO_EVENT_WIFI_STA_CONNECTED) {
    Serial.println("WiFi event: associated");
  } else if (ev == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    wifiEverConnected = true;
    Serial.print("WiFi event: got IP ");
    Serial.println(WiFi.localIP());
  }
}

void wifiTryOne(unsigned long now) {
  if (wifiAttempts >= wifiNetCount) {
    wifiPhase = WIFI_PHASE_IDLE;
    wifiRetryAt = now + 60000UL;   // try the whole list again in a minute

    // Nothing in the list worked. If the setup portal is off, power-cycle the
    // radio; this clears the rare state where the station stops seeing any AP
    // until a reboot.
    if (!wifiApActive) {
      Serial.println("WiFi radio reset");
      WiFi.mode(WIFI_OFF);
      delay(250);
      WiFi.mode(WIFI_STA);
      delay(50);
    }

    Serial.println("No saved network reachable - opening the setup portal");
    wifiStartAP();   // recovery: let the user reconfigure
    return;
  }

  WiFi.mode(wifiApActive ? WIFI_AP_STA : WIFI_STA);

  // Clear any previous SSID first. Without erasing it, the stack can still be
  // scanning for a network that just failed and quietly ignores the next
  // begin(), which looks like "no AP found" for every saved network.
  WiFi.disconnect(true, 0);
  delay(25);

  WiFi.begin(wifiNets[wifiTryIndex].ssid, wifiNets[wifiTryIndex].pass);
  wifiTryAt = now;
  wifiPhase = WIFI_PHASE_TRYING;
  wifiLastAttempt = (int8_t)wifiTryIndex;
  wifiLastReason = 0;

  Serial.print("WiFi trying: ");
  Serial.println(wifiNets[wifiTryIndex].ssid);
}

void startWiFi() {
  WiFi.persistent(false);   // credentials live in our NVS, not the WiFi stack
  WiFi.setAutoReconnect(true);
  WiFi.onEvent(onWifiEvent);   // reason codes for the serial log and diagnostics

  // The router is usually in the same room; a lower TX power saves a
  // little current and a lot of heat without hurting the link.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  // The desk assistant is USB powered, so trade a little idle current for a
  // responsive web studio: with modem sleep on, the AP buffers our replies
  // and HTTP round trips stretch to whole seconds.
  WiFi.setSleep(false);

  wifiLoadNets();

  wifiBuildApPass();
  Serial.print("Setup AP: ");
  Serial.print(WIFI_SETUP_AP_SSID);
  Serial.print("  password: ");
  Serial.println(wifiApPass);

  // Power saving: the AP is OFF by default. Hold the button for 3 s to
  // switch it on (see handleButton), or hold it while powering on.
  if (digitalRead(BUTTON_PIN) == LOW) {
    wifiSkipSta = true;
    Serial.println("Boot button held - setup mode");
  }

  if (wifiSkipSta || wifiNetCount == 0) {
    wifiStartAP();   // nothing to join: keep the portal up for setup
    wifiPhase = WIFI_PHASE_IDLE;
    return;
  }

  WiFi.mode(WIFI_STA);
  wifiStartIndex = (wifiLastGood >= 0 && wifiLastGood < (int8_t)wifiNetCount)
                     ? (uint8_t)wifiLastGood : 0;
  wifiAttempts = 0;
  wifiTryIndex = wifiStartIndex;
  wifiTryOne(millis());
}

// Applies the selected POSIX timezone and (re)starts SNTP. Called when
// WiFi connects, when the TZ setting changes, and once a day.
void applyTimezone() {
  configTzTime(TZ_TABLE[tzIndex].posix, "pool.ntp.org", "time.google.com");
  ntpStarted = true;
  ntpLastSync = millis();

  Serial.print("TZ: ");
  Serial.print(TZ_TABLE[tzIndex].label);
  Serial.print(" (");
  Serial.print(TZ_TABLE[tzIndex].posix);
  Serial.println(")");
}

void manageWiFi(unsigned long now) {
  // Daily NTP re-sync: keeps the clock honest across DST changes and
  // long uptimes.
  if (wifiPhase == WIFI_PHASE_OK && WiFi.status() == WL_CONNECTED &&
      ntpStarted && elapsed(now, ntpLastSync) >= 24UL * 3600UL * 1000UL) {
    applyTimezone();
  }

  // Turn the setup portal off again once connected and the window ends
  if (wifiApActive && WiFi.status() == WL_CONNECTED && reached(now, wifiApUntil)) {
    wifiStopAP();
  }

  if (wifiPhase == WIFI_PHASE_TRYING) {
    if (WiFi.status() == WL_CONNECTED) {
      wifiPhase = WIFI_PHASE_OK;

      int8_t prev = wifiLastGood;
      wifiLastGood = (int8_t)wifiTryIndex;
      if (prev != wifiLastGood) wifiSaveNets();

      Serial.println("WiFi connected");
      Serial.print("IP: ");
      Serial.println(WiFi.localIP());
      Serial.print("RSSI: ");
      Serial.println(WiFi.RSSI());

      // Modem sleep buffers incoming packets until the next DTIM, which makes
      // the web studio feel seconds behind. It is a USB desk device, so keep
      // the radio awake.
      WiFi.setSleep(false);
      {
        wifi_ps_type_t psMode = WIFI_PS_MIN_MODEM;
        esp_wifi_get_ps(&psMode);
        Serial.printf("WiFi power save: %d (0=none, 1=min, 2=max)\n", (int)psMode);
      }

      if (!ntpStarted) {
        applyTimezone();
      }

      // Give the user a fresh 5-minute window on the setup portal
      wifiApUntil = now + WIFI_AP_ON_MS;

      screenDirty = true;
      return;
    }

    if (elapsed(now, wifiTryAt) > WIFI_TRY_TIMEOUT_MS) {
      wifiLastStatus = (uint8_t)WiFi.status();
      Serial.print("WiFi failed: ");
      Serial.print(wifiNets[wifiTryIndex].ssid);
      Serial.print(" status=");
      Serial.print(wifiLastStatus);
      Serial.print(" reason=");
      Serial.print(wifiLastReason);
      Serial.print(" (");
      Serial.print(WiFi.disconnectReasonName((wifi_err_reason_t)wifiLastReason));
      Serial.println(")");

      wifiAttempts++;
      if (wifiAttempts < wifiNetCount) {
        // Rotate through the rest of the list, wrapping back to the start,
        // so one dead preferred network never hides the working ones.
        wifiTryIndex = (uint8_t)((wifiStartIndex + wifiAttempts) % wifiNetCount);
      }
      wifiTryOne(now);
    }
    return;
  }

  if (wifiPhase == WIFI_PHASE_OK && WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected - retrying");
    wifiPhase = WIFI_PHASE_IDLE;
    wifiStartIndex = (wifiLastGood >= 0 && wifiLastGood < (int8_t)wifiNetCount)
                       ? (uint8_t)wifiLastGood : 0;
    wifiAttempts = 0;
    wifiTryIndex = wifiStartIndex;
    wifiTryOne(now);
    screenDirty = true;
    return;
  }

  // All saved networks failed: try the list again every minute, so a router
  // that was just rebooting is still picked up without a power cycle.
  if (wifiPhase == WIFI_PHASE_IDLE && !wifiSkipSta && wifiNetCount > 0 &&
      reached(now, wifiRetryAt)) {
    wifiStartIndex = 0;
    wifiAttempts = 0;
    wifiTryIndex = 0;
    wifiTryOne(now);
  }
}

// =====================================================
// WEATHER  (network code runs in its own task on core 0)
// =====================================================

// Finds the start of an object, e.g. "current":{ ... }. Matching the
// brace (not just the key) skips the "current_units" object, which has
// the same keys but string values.
static const char* jsonObjectStart(const char* json, const char* key) {
  char pat[24];
  snprintf(pat, sizeof(pat), "\"%s\":{", key);

  const char* p = strstr(json, pat);
  return p ? p + strlen(pat) : nullptr;
}

// Reads the first number after "key": in the given text. No String,
// no allocation - the caller passes payload.c_str().
static bool jsonFindNumber(const char* from, const char* key, float& result) {
  if (!from) return false;

  char pat[40];
  snprintf(pat, sizeof(pat), "\"%s\":", key);

  const char* p = strstr(from, pat);
  if (!p) return false;

  p += strlen(pat);

  char* end = nullptr;
  float v = strtof(p, &end);
  if (end == p) return false;

  result = v;
  return true;
}

// Reads the first n numbers of an array such as "tmax":[29.1,27.4].
static bool jsonFindArrayN(const char* from, const char* key, float* out, int n) {
  if (!from) return false;

  char pat[40];
  snprintf(pat, sizeof(pat), "\"%s\":[", key);

  const char* p = strstr(from, pat);
  if (!p) return false;

  p += strlen(pat);

  for (int i = 0; i < n; i++) {
    char* end = nullptr;
    float v = strtof(p, &end);
    if (end == p) return false;

    out[i] = v;
    p = end;

    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
    if (*p == ',') p++;
    else if (i < n - 1) return false;
  }

  return true;
}

// Start of an array such as "results":[ ... ].
static const char* jsonArrayStart(const char* json, const char* key) {
  char pat[40];
  snprintf(pat, sizeof(pat), "\"%s\":[", key);

  const char* p = strstr(json, pat);
  return p ? p + strlen(pat) : nullptr;
}

// Reads a quoted string such as "name":"Bengaluru". Handles \" and \\;
// other backslash escapes are copied literally.
static bool jsonFindString(const char* from, const char* key, char* out, size_t outLen) {
  if (!from || !out || outLen == 0) return false;

  char pat[40];
  snprintf(pat, sizeof(pat), "\"%s\":\"", key);

  const char* p = strstr(from, pat);
  if (!p) return false;

  p += strlen(pat);

  size_t i = 0;
  while (*p && *p != '"' && i + 1 < outLen) {
    if (*p == '\\' && p[1]) p++;
    out[i++] = *p++;
  }

  out[i] = '\0';
  return i > 0;
}

// Percent-encode a city name for an outbound query string.
static void urlEncode(const char* in, char* out, size_t outLen) {
  static const char* hex = "0123456789ABCDEF";
  size_t o = 0;

  for (const unsigned char* p = (const unsigned char*)in; *p && o + 4 < outLen; p++) {
    bool safe = (*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') ||
                (*p >= '0' && *p <= '9') || *p == '-' || *p == '_' ||
                *p == '.' || *p == '~';

    if (safe) {
      out[o++] = (char)*p;
    } else {
      out[o++] = '%';
      out[o++] = hex[*p >> 4];
      out[o++] = hex[*p & 0x0F];
    }
  }

  out[o] = '\0';
}

// Open-Meteo geocoding: city name in, latitude/longitude out. No API key.
bool geocodeCity(const char* city, char* name, size_t nameLen,
                 float& lat, float& lon, char* country, size_t countryLen,
                 char* err, size_t errLen) {
  if (WiFi.status() != WL_CONNECTED) {
    strlcpy(err, "WiFi offline", errLen);
    return false;
  }

  if (!city || !*city) {
    strlcpy(err, "Type a city", errLen);
    return false;
  }

  char enc[96];
  char url[260];
  urlEncode(city, enc, sizeof(enc));

  snprintf(url, sizeof(url),
    "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=en&format=json",
    enc);

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(8000);
  http.setReuse(false);

  if (!http.begin(client, url)) {
    strlcpy(err, "Search begin failed", errLen);
    return false;
  }

  int codeHTTP = http.GET();

  if (codeHTTP != HTTP_CODE_OK) {
    snprintf(err, errLen, "Search HTTP %d", codeHTTP);
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  const char* arr = jsonArrayStart(payload.c_str(), "results");

  if (!arr || *arr == ']') {
    strlcpy(err, "City not found", errLen);
    return false;
  }

  const char* first = strchr(arr, '{');
  const char* close = strchr(arr, ']');

  if (!first || (close && first > close)) {
    strlcpy(err, "City not found", errLen);
    return false;
  }

  float la, lo;

  if (!jsonFindString(first, "name", name, nameLen) ||
      !jsonFindNumber(first, "latitude", la) ||
      !jsonFindNumber(first, "longitude", lo)) {
    strlcpy(err, "Search parse failed", errLen);
    return false;
  }

  lat = la;
  lon = lo;

  if (!jsonFindString(first, "country", country, countryLen)) {
    country[0] = '\0';
  }

  return true;
}

const char* aqiLabel(int aqi) {
  if (aqi <= 20)  return "GOOD";
  if (aqi <= 40)  return "FAIR";
  if (aqi <= 60)  return "MODERATE";
  if (aqi <= 80)  return "POOR";
  if (aqi <= 100) return "VERY POOR";
  return "EXTREME";
}

const char* weatherDescription(int code) {
  if (code == 0) return "Clear sky";
  if (code == 1) return "Mainly clear";
  if (code == 2) return "Partly cloudy";
  if (code == 3) return "Cloudy";

  if (code == 45 || code == 48) return "Foggy";

  if (code >= 51 && code <= 55) return "Drizzle";
  if (code >= 56 && code <= 57) return "Freezing drizzle";

  if (code >= 61 && code <= 65) return "Rain";
  if (code >= 66 && code <= 67) return "Freezing rain";

  if (code >= 71 && code <= 77) return "Snow";

  if (code >= 80 && code <= 82) return "Rain showers";
  if (code >= 85 && code <= 86) return "Snow showers";

  if (code >= 95 && code <= 99) return "Thunderstorm";

  return "Unknown";
}

// Runs inside the weather task. It only touches LOCAL variables;
// the result is copied into the shared globals by weatherTask().
bool fetchWeather(WeatherData &out, float lat, float lon, char* err, size_t errLen) {
  if (WiFi.status() != WL_CONNECTED) {
    strlcpy(err, "WiFi disconnected", errLen);
    return false;
  }

  Serial.println("Fetching weather...");

  char url[460];
  snprintf(url, sizeof(url),
    "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m,is_day"
    "&hourly=precipitation_probability&forecast_hours=3"
    "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
    "&forecast_days=4"
    "&temperature_unit=celsius&wind_speed_unit=kmh&timezone=auto",
    lat, lon);

  WiFiClientSecure client;

  // Prototype only: certificate validation disabled.
  // Use client.setCACert(...) before treating this as a finished product.
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(10000);
  http.setReuse(false);

  if (!http.begin(client, url)) {
    strlcpy(err, "HTTP begin failed", errLen);
    return false;
  }

  int codeHTTP = http.GET();

  Serial.print("Weather HTTP code: ");
  Serial.println(codeHTTP);

  if (codeHTTP != HTTP_CODE_OK) {
    snprintf(err, errLen, "HTTP error %d", codeHTTP);
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  const char* json = payload.c_str();
  const char* current = jsonObjectStart(json, "current");

  if (!current) {
    strlcpy(err, "Current data missing", errLen);
    return false;
  }

  float temp, feels, humidity, wind, code, isDay;

  bool valid =
    jsonFindNumber(current, "temperature_2m", temp) &&
    jsonFindNumber(current, "apparent_temperature", feels) &&
    jsonFindNumber(current, "relative_humidity_2m", humidity) &&
    jsonFindNumber(current, "wind_speed_10m", wind) &&
    jsonFindNumber(current, "weather_code", code) &&
    jsonFindNumber(current, "is_day", isDay);

  if (!valid) {
    strlcpy(err, "Weather parse failed", errLen);
    return false;
  }

  out.temp = temp;
  out.feels = feels;
  out.humidity = humidity;
  out.wind = wind;
  out.code = (int)code;
  out.isDay = (isDay >= 0.5f);

  // Forecast arrays: index 0 is today, indices 1..3 are the next three days.
  const char* daily = jsonObjectStart(json, "daily");
  float tmax[4], tmin[4], rain[4], wc[4];

  out.forecastValid = daily &&
    jsonFindArrayN(daily, "temperature_2m_max", tmax, 4) &&
    jsonFindArrayN(daily, "temperature_2m_min", tmin, 4) &&
    jsonFindArrayN(daily, "precipitation_probability_max", rain, 4) &&
    jsonFindArrayN(daily, "weather_code", wc, 4);

  if (out.forecastValid) {
    for (int i = 0; i < 3; i++) {
      out.fc[i].tmax = tmax[i + 1];
      out.fc[i].tmin = tmin[i + 1];
      out.fc[i].rain = rain[i + 1];
      out.fc[i].code = (int)wc[i + 1];
    }

    out.tmax = out.fc[0].tmax;
    out.tmin = out.fc[0].tmin;
    out.rain = out.fc[0].rain;
    out.tomorrowCode = out.fc[0].code;
  } else {
    for (int i = 0; i < 3; i++) {
      out.fc[i].tmax = 0;
      out.fc[i].tmin = 0;
      out.fc[i].rain = 0;
      out.fc[i].code = -1;
    }

    out.tmax = 0;
    out.tmin = 0;
    out.rain = 0;
    out.tomorrowCode = -1;
  }

  // Next three hours of rain probability: index 0 is the current hour.
  const char* hourly = jsonObjectStart(json, "hourly");
  float pr[3];

  if (hourly && jsonFindArrayN(hourly, "precipitation_probability", pr, 3)) {
    out.rainNextHour = (int)fmaxf(pr[0], fmaxf(pr[1], pr[2]));
  } else {
    out.rainNextHour = 0;
  }

  out.aqi = -1;
  out.pm25 = 0;

  return true;
}

// Second request, same task: does not invalidate the weather if it fails.
bool fetchAirQuality(float lat, float lon, int& aqi, float& pm25, char* err, size_t errLen) {
  char url[192];
  snprintf(url, sizeof(url),
    "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.4f&longitude=%.4f"
    "&current=european_aqi,pm2_5",
    lat, lon);

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(8000);
  http.setReuse(false);

  if (!http.begin(client, url)) {
    strlcpy(err, "AQI begin failed", errLen);
    return false;
  }

  int codeHTTP = http.GET();

  if (codeHTTP != HTTP_CODE_OK) {
    snprintf(err, errLen, "AQI HTTP %d", codeHTTP);
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  const char* current = jsonObjectStart(payload.c_str(), "current");
  if (!current) {
    strlcpy(err, "AQI data missing", errLen);
    return false;
  }

  float a, p;
  if (!jsonFindNumber(current, "european_aqi", a)) {
    strlcpy(err, "AQI parse failed", errLen);
    return false;
  }

  if (jsonFindNumber(current, "pm2_5", p)) pm25 = p;

  aqi = (int)(a + 0.5f);
  return true;
}

void weatherTask(void*) {
  for (;;) {
    // Sleep until loop() sends a notification ("wake up, fetch!")
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    weatherLoading = true;

    // Snapshot the location so a web edit cannot change it mid-request.
    float lat, lon;
    xSemaphoreTake(weatherMutex, portMAX_DELAY);
    lat = weatherLat;
    lon = weatherLon;
    xSemaphoreGive(weatherMutex);

    WeatherData fresh = {};
    fresh.code = -1;
    fresh.aqi = -1;
    fresh.tomorrowCode = -1;
    fresh.isDay = true;

    char err[24] = "";
    bool ok = fetchWeather(fresh, lat, lon, err, sizeof(err));

    // Air quality is a separate endpoint; a failure here must not throw
    // away the weather data we just fetched.
    if (ok) {
      char aqiErr[24] = "";
      int aqi = -1;
      float pm = 0;

      if (fetchAirQuality(lat, lon, aqi, pm, aqiErr, sizeof(aqiErr))) {
        fresh.aqi = aqi;
        fresh.pm25 = pm;
      } else {
        Serial.print("AQI error: ");
        Serial.println(aqiErr);
      }
    }

    // Commit all fields at once under the mutex so the display
    // never sees a half-updated set of values.
    xSemaphoreTake(weatherMutex, portMAX_DELAY);

    if (ok) {
      if (fresh.aqi < 0) {           // keep the last known AQI
        fresh.aqi = weather.aqi;
        fresh.pm25 = weather.pm25;
      }

      weather = fresh;
      weatherValid = true;
      weatherError[0] = '\0';
      weatherUpdatedAt = millis();
      nextWeatherAttempt = millis() + WEATHER_REFRESH_MS;
      Serial.println("Weather updated successfully");
    } else {
      strlcpy(weatherError, err, sizeof(weatherError));
      nextWeatherAttempt = millis() + WEATHER_RETRY_MS;
      Serial.print("Weather error: ");
      Serial.println(weatherError);
    }

    xSemaphoreGive(weatherMutex);

    weatherLoading = false;
    screenDirty = true;
  }
}

// Called from loop(): just decides WHEN to fetch, never blocks.
// Fetching happens in the background even when the weather page is
// closed, so the page already has data when you open it.
void serviceWeather(unsigned long now) {
  if (!wifiConfigured() || weatherTaskHandle == nullptr) return;
  if (WiFi.status() != WL_CONNECTED) return;
  if (weatherLoading) return;
  if (!reached(now, nextWeatherAttempt)) return;

  weatherLoading = true;                       // claim it before the task wakes
  nextWeatherAttempt = now + WEATHER_RETRY_MS; // provisional; task overwrites it

  xTaskNotifyGive(weatherTaskHandle);
  screenDirty = true;
}

// =====================================================
// WEATHER-REACTIVE EXPRESSIONS
// =====================================================

// Maps a weather code and temperature to a fitting expression.
Expression weatherToExpression(int weatherCode, float temp, bool isDay) {
  // Extreme cold -> anxious shiver
  if (temp < 5.0f) return ANXIOUS_EYES;

  // Extreme heat -> sleepy/exhausted
  if (temp > 40.0f) return SLEEPY_EYES;

  // Thunderstorm -> anxious
  if (weatherCode >= 95) return ANXIOUS_EYES;

  // Rain/drizzle -> crying (sympathy rain)
  if ((weatherCode >= 51 && weatherCode <= 67) ||
      (weatherCode >= 80 && weatherCode <= 82)) return CRYING_EYES;

  // Snow -> excited wonder
  if (weatherCode >= 71 && weatherCode <= 86) return EXCITED_EYES;

  // Fog -> bored
  if (weatherCode == 45 || weatherCode == 48) return BORED_EYES;

  // Clear sky: cool sunglasses by day, sleepy by night
  if (weatherCode == 0) return isDay ? COOL_EYES : SLEEPY_EYES;

  // Mainly clear / partly cloudy -> happy
  if (weatherCode == 1 || weatherCode == 2) return HAPPY_EYES;

  // Cloudy -> normal
  return NORMAL_EYES;
}

// Called from loop(). Suggests an expression based on the latest
// weather data, but backs off if the user recently changed it manually.
void updateWeatherExpression(unsigned long now) {
  // Only check once a second; weather changes slowly
  static unsigned long lastCheck = 0;
  if (elapsed(now, lastCheck) < 1000) return;
  lastCheck = now;

  if (!weatherValid) return;

  WeatherData w;
  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  w = weather;
  xSemaphoreGive(weatherMutex);

  // Rain alert: independent of the current page, but it respects the
  // buzzer mute and quiet hours (it is informational, not an alarm).
  static unsigned long lastRainAlert = 0;
  if (rainAlertsEnabled && w.rainNextHour >= 60 && w.code < 51 &&
      (lastRainAlert == 0 || elapsed(now, lastRainAlert) >= 6UL * 3600UL * 1000UL)) {
    lastRainAlert = now;

    buzzerPlay(BEEP_DOUBLE, sizeof(BEEP_DOUBLE) / sizeof(BEEP_DOUBLE[0]));
    requestExpression(SURPRISED_EYES);

    Serial.print("Rain alert: ");
    Serial.print(w.rainNextHour);
    Serial.println("% next hour");
  }

  if (currentPage != EYES_PAGE) return;
  if (currentReaction != NO_REACTION) return;
  if (autoSleeping) return;

  // Respect the user's manual choice for 60 seconds
  if (elapsed(now, lastManualExpressionChange) < WEATHER_EXPRESSION_LOCKOUT_MS) return;

  Expression suggested = weatherToExpression(w.code, w.temp, w.isDay);

  if ((int)suggested != lastWeatherExpression) {
    lastWeatherExpression = (int)suggested;
    weatherExpressionActive = true;
    requestExpression(suggested);

    Serial.print("Weather expression: ");
    Serial.println(expressionNames[suggested]);
  }
}

// The user just picked a face. Remember which weather face would apply right
// now, so it is not re-applied when the 60 s manual lockout ends - the chosen
// face stays until the weather itself changes.
void markWeatherSuggestionConsumed() {
  if (!weatherValid) return;

  WeatherData w;
  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  w = weather;
  xSemaphoreGive(weatherMutex);

  lastWeatherExpression = (int)weatherToExpression(w.code, w.temp, w.isDay);
}

// Auto face rotation for the web expression picker. Weather still wins when
// the weather itself changes; between those changes the face advances every
// N seconds. N = 0 means "weather only", the original behaviour.
void updateAutoExpression(unsigned long now) {
  if (!expressionAuto) return;
  if (expressionIntervalSec == 0) return;
  if (currentPage != EYES_PAGE) return;
  if (menuActive || autoSleeping || transitionActive) return;
  if (currentReaction != NO_REACTION) return;
  if (expressionChangePending) return;

  unsigned long intervalMs = (unsigned long)expressionIntervalSec * 1000UL;
  if (elapsed(now, lastFaceRequestAt) < intervalMs) return;

  Expression base = expressionChangePending ? pendingExpression : currentExpression;
  Expression next = (Expression)((base + 1) % EXPRESSION_COUNT);

  requestExpression(next);

  Serial.print("Auto face: ");
  Serial.println(expressionNames[next]);
}

// =====================================================
// INFO PAGES
// =====================================================

bool getTimeNow(struct tm &t) {
  time_t n = time(nullptr);

  if (n < 1700000000L) return false;   // clock not synced yet

  localtime_r(&n, &t);
  return true;
}

void drawClockPage() {
  display.clearDisplay();

  struct tm t;

  if (!getTimeNow(t)) {
    drawCenteredText("NO TIME", 15, 2);
    drawCenteredText("Connect to Wi-Fi", 38);
    drawCenteredText("or hold 3s for setup", 50);
    finishRender();
    return;
  }

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  char dateBuf[20];
  strftime(dateBuf, sizeof(dateBuf), "%a %d %b", &t);

  display.setCursor(2, 2);
  display.print(dateBuf);

  // Outdoor temperature on the right, if the weather task has data.
  WeatherData w;
  bool haveWeather;

  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  w = weather;
  haveWeather = weatherValid;
  xSemaphoreGive(weatherMutex);

  if (haveWeather) {
    char temp[10];
    snprintf(temp, sizeof(temp), "%d C", (int)lroundf(w.temp));
    drawRightText(temp, 126, 2);
  }

  // Big time: size 4 is 120 px wide for "12:34", so it fills the panel.
  char timeBuf[8];
  strftime(timeBuf, sizeof(timeBuf), clock24h ? "%H:%M" : "%I:%M", &t);
  drawCenteredText(timeBuf, 11, 4);

  // The bottom strip is a seconds sweep plus a "how much of the day" readout.
  drawBar(4, 47, 120, 4, t.tm_sec / 59.0f);

  char left[12];
  char right[16];

  snprintf(left, sizeof(left), "%02d SEC", t.tm_sec);

  int dayPct = ((t.tm_hour * 60 + t.tm_min) * 100) / 1440;

  if (clock24h) {
    snprintf(right, sizeof(right), "%d%% DAY", dayPct);
  } else {
    snprintf(right, sizeof(right), "%s %d%%", (t.tm_hour < 12) ? "AM" : "PM", dayPct);
  }

  display.setTextSize(1);
  display.setCursor(4, 54);
  display.print(left);
  drawRightText(right, 124, 54);

  finishRender();
}

// =====================================================
// ALARM CLOCK + QUIET HOURS
// =====================================================

static const BeepStep BEEP_ALARM[] = {
  { 160, 90 }, { 160, 90 }, { 160, 520 },
  { 160, 90 }, { 160, 90 }, { 160, 900 }
};

// After 20 s the pattern gets denser. An active buzzer has no volume
// control, so urgency has to come from rhythm.
static const BeepStep BEEP_ALARM_LOUD[] = {
  { 120, 60 }, { 120, 60 }, { 120, 60 }, { 120, 400 },
  { 120, 60 }, { 120, 60 }, { 120, 60 }, { 120, 700 }
};

AlarmSlot& currentAlarm() {
  return alarms[alarmSlot];
}

const char* alarmDaysLabel(uint8_t days) {
  if (days == ALARM_DAYS_ALL) return "EVERY DAY";
  if (days == ALARM_DAYS_WEEKDAYS) return "WEEKDAYS";
  if (days == ALARM_DAYS_WEEKENDS) return "WEEKENDS";
  return "CUSTOM";
}

void alarmCycleDays() {
  uint8_t d = currentAlarm().days;

  if (d == ALARM_DAYS_ALL) d = ALARM_DAYS_WEEKDAYS;
  else if (d == ALARM_DAYS_WEEKDAYS) d = ALARM_DAYS_WEEKENDS;
  else d = ALARM_DAYS_ALL;

  currentAlarm().days = d;
}

// Local day key: YYYY * 1000 + day-of-year. Stable across DST and
// timezone changes, unlike dividing the UTC epoch by 86400.
uint32_t localDayKey(const struct tm& t) {
  return (uint32_t)(t.tm_year + 1900) * 1000UL + (uint32_t)t.tm_yday;
}

bool quietHoursActive() {
  if (!quietHoursEnabled) return false;
  if (quietStartHour == quietEndHour) return false;

  struct tm t;
  if (!getTimeNow(t)) return false;      // no clock yet -> stay audible

  int h = t.tm_hour;

  if (quietStartHour < quietEndHour) {
    return h >= quietStartHour && h < quietEndHour;
  }

  return h >= quietStartHour || h < quietEndHour;   // window wraps midnight
}

void alarmDismiss() {
  if (!alarmRinging) return;

  alarmRinging = false;
  alarmSnoozeUntil = 0;
  buzzerStop();
  screenDirty = true;

  Serial.println("Alarm dismissed");
}

void alarmSnooze(unsigned long now) {
  if (!alarmRinging) return;

  alarmRinging = false;
  buzzerStop();
  alarmSnoozeUntil = now + 9UL * 60UL * 1000UL;
  screenDirty = true;

  Serial.println("Alarm snoozed 9 min");
}

void alarmTrigger(unsigned long now) {
  alarmRinging = true;
  alarmRingStart = now;
  alarmRingUntil = now + 60000UL;        // rings for one minute, then gives up
  alarmRepeatAt = now + 3000UL;
  alarmSnoozeUntil = 0;
  b1TapCount = 0;                        // drop any half-finished page tap

  buzzerStart(BEEP_ALARM, sizeof(BEEP_ALARM) / sizeof(BEEP_ALARM[0]));

  requestExpression(SURPRISED_EYES);
  registerActivity(now);                 // wake the screen

  if (menuActive) closeSettingsMenu();
  if (currentPage != ALARM_PAGE) changePage(ALARM_PAGE);
  screenDirty = true;

  Serial.print("ALARM slot ");
  Serial.println(alarmSlot + 1);
}

void updateAlarm(unsigned long now) {
  // A snoozed alarm fires again when its deadline arrives.
  if (alarmSnoozeUntil && reached(now, alarmSnoozeUntil)) {
    alarmSnoozeUntil = 0;
    alarmTrigger(now);
  }

  if (alarmRinging) {
    if (reached(now, alarmRingUntil)) {
      alarmDismiss();
    } else if (!buzzerSeq && (long)(now - alarmRepeatAt) >= 0) {
      bool loud = elapsed(now, alarmRingStart) >= 20000UL;
      const BeepStep* seq = loud ? BEEP_ALARM_LOUD : BEEP_ALARM;
      uint8_t len = loud
        ? (uint8_t)(sizeof(BEEP_ALARM_LOUD) / sizeof(BEEP_ALARM_LOUD[0]))
        : (uint8_t)(sizeof(BEEP_ALARM) / sizeof(BEEP_ALARM[0]));

      buzzerStart(seq, len);
      alarmRepeatAt = now + (loud ? 2200UL : 3000UL);
    }

    if (currentPage != ALARM_PAGE) changePage(ALARM_PAGE);   // retry mid-wipe
  }

  // Only look at the clock once per second, not once per loop.
  static time_t lastCheck = 0;
  time_t n = time(nullptr);
  if (n == lastCheck) return;
  lastCheck = n;

  struct tm t;
  if (!getTimeNow(t)) return;

  uint32_t day = localDayKey(t);

  for (uint8_t i = 0; i < ALARM_SLOTS; i++) {
    AlarmSlot& a = alarms[i];

    if (!a.enabled) continue;
    if (t.tm_hour != (int)a.hour || t.tm_min != (int)a.minute) continue;
    if (!(a.days & (1 << t.tm_wday))) continue;
    if (a.lastDay == day) continue;

    a.lastDay = day;
    alarmSlot = i;                 // show the slot that fired
    focusSaveStats();
    alarmTrigger(now);
    break;                         // one alarm at a time
  }
}

// A tap adds one to the selected field; editing also arms the alarm.
void alarmAdjust(int delta) {
  AlarmSlot& a = currentAlarm();

  if (alarmField == 0) {
    a.hour = (uint8_t)((a.hour + 24 + delta) % 24);
  } else if (alarmField == 1) {
    a.minute = (uint8_t)((a.minute + 60 + delta) % 60);
  } else {
    alarmCycleDays();
  }

  if (!a.enabled) a.enabled = true;

  focusSaveStats();
  screenDirty = true;
}

void alarmNextField() {
  alarmField = (uint8_t)((alarmField + 1) % 3);
  screenDirty = true;
}

void alarmNextSlot() {
  alarmSlot = (uint8_t)((alarmSlot + 1) % ALARM_SLOTS);
  alarmField = 0;
  screenDirty = true;
}

void alarmToggle() {
  AlarmSlot& a = currentAlarm();

  a.enabled = !a.enabled;
  if (!a.enabled && alarmRinging) alarmDismiss();

  focusSaveStats();
  screenDirty = true;
}

void drawAlarmPage() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  AlarmSlot& a = currentAlarm();

  char head[14];
  snprintf(head, sizeof(head), "ALARM %u/%u", (unsigned)(alarmSlot + 1), (unsigned)ALARM_SLOTS);
  display.setCursor(2, 2);
  display.print(head);

  if (alarmRinging) {
    drawRightChip(126, 0, "RING", true);
  } else {
    drawRightChip(126, 0, a.enabled ? "ON" : "OFF", a.enabled);
  }

  char buf[8];
  snprintf(buf, sizeof(buf), "%02u:%02u", (unsigned)a.hour, (unsigned)a.minute);
  drawCenteredText(buf, 9, 3);

  // Underline the hour/minute field a tap will change.
  int w = textWidth(buf, 3);
  int x0 = (SCREEN_WIDTH - w) / 2;

  if (alarmField == 0) {
    display.fillRect(x0, 34, 2 * 18 - 2, 2, SSD1306_WHITE);
  } else if (alarmField == 1) {
    display.fillRect(x0 + 3 * 18, 34, 2 * 18 - 2, 2, SSD1306_WHITE);
  }

  // The day preset is the third field: a filled pill when selected.
  const char* days = alarmDaysLabel(a.days);

  if (alarmField == 2) {
    int dw = textWidth(days);
    int dx = (SCREEN_WIDTH - dw) / 2;

    display.fillRoundRect(dx - 4, 38, dw + 8, 10, 3, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(dx, 40);
    display.print(days);
    display.setTextColor(SSD1306_WHITE);
  } else {
    drawCenteredText(days, 40);
  }

  if (alarmRinging) {
    drawCenteredText("TAP=SNOOZE HOLD=STOP", 54);
  } else if (alarmSnoozeUntil) {
    drawCenteredText("SNOOZED 9 MIN", 54);
  } else {
    drawCenteredText("TAP +1  HOLD FIELD", 48);
    drawCenteredText("HOLD B1 ON/OFF", 56);
  }

  finishRender();
}

// =====================================================
// CALENDAR PAGE
// =====================================================

static const char* const MONTH_NAMES[12] = {
  "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
  "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
};

int calMonthOffset = 0;          // months away from the current month

static bool isLeapYear(int y) {
  return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int daysInMonth(int y, int m) {
  static const uint8_t dim[12] = { 31, 28, 31, 30, 31, 30,
                                   31, 31, 30, 31, 30, 31 };
  if (m == 1 && isLeapYear(y)) return 29;
  return dim[m];
}

// Days since 1970-01-01 for a civil date (Howard Hinnant's algorithm).
// Matches time(nullptr) / 86400 in UTC, so the countdown is DST-proof.
static uint32_t dateToDayNumber(int y, int m, int d) {
  y -= (m <= 2);
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;

  return (uint32_t)(era * 146097 + (int)doe - 719468);
}

void calShiftMonth(int delta) {
  calMonthOffset = constrain(calMonthOffset + delta, -120, 120);
  screenDirty = true;
}

void calJumpToToday() {
  calMonthOffset = 0;
  screenDirty = true;
}

void drawCalendarPage() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  struct tm now_tm;

  if (!getTimeNow(now_tm)) {
    drawCenteredText("NO TIME", 20, 2);
    drawCenteredText("Connect to Wi-Fi", 42);
    finishRender();
    return;
  }

  int baseYear = now_tm.tm_year + 1900;
  int baseMonth = now_tm.tm_mon;
  int today = now_tm.tm_mday;

  int total = baseYear * 12 + baseMonth + calMonthOffset;
  int year = total / 12;
  int month = total % 12;
  if (month < 0) { month += 12; year -= 1; }

  // Event countdown: when an event is set, the right slot shows the
  // days left. Within a week the label takes over the header so it is
  // impossible to miss.
  int32_t eventDays = 0;
  bool eventSet = (calEventDay != 0);

  if (eventSet) {
    eventDays = (int32_t)calEventDay - (int32_t)(time(nullptr) / 86400);
  }

  char head[16];

  if (eventSet && calEventLabel[0] && eventDays >= 0 && eventDays <= 7) {
    char lbl[10];
    strlcpy(lbl, calEventLabel, sizeof(lbl));
    snprintf(head, sizeof(head), "%s", lbl);
  } else {
    snprintf(head, sizeof(head), "%s %d", MONTH_NAMES[month], year);
  }

  drawCenteredText(head, 0);

  if (eventSet) {
    char cd[12];

    if (eventDays == 0) strlcpy(cd, "TODAY", sizeof(cd));
    else if (eventDays > 0) snprintf(cd, sizeof(cd), "%ldD", (long)eventDays);
    else snprintf(cd, sizeof(cd), "%ldD AGO", (long)-eventDays);

    drawRightText(cd, 126, 0);
  } else {
    // TAP = next month, HOLD = back to today, B2 hold = previous month
    drawRightText(calMonthOffset == 0 ? "TODAY" : "TAP>", 126, 0);
  }

  // Weekday initials, Sunday first
  static const char WD[8] = "SMTWTFS";
  for (int c = 0; c < 7; c++) {
    char b[2] = { WD[c], 0 };
    int w = textWidth(b);
    display.setCursor(1 + c * 18 + (17 - w) / 2, 9);
    display.print(b);
  }

  // Which weekday does the 1st of this month fall on?
  struct tm first = {};
  first.tm_year = year - 1900;
  first.tm_mon = month;
  first.tm_mday = 1;
  first.tm_hour = 12;            // midday avoids DST edge cases
  first.tm_isdst = -1;

  time_t ft = mktime(&first);
  if (ft == (time_t)-1) { finishRender(); return; }
  localtime_r(&ft, &first);

  int startWday = first.tm_wday;
  int ndays = daysInMonth(year, month);

  // 6 rows x 7 columns covers any month layout
  for (int i = 0; i < 42; i++) {
    int day = i - startWday + 1;
    if (day < 1 || day > ndays) continue;

    int c = i % 7;
    int r = i / 7;
    int cx = 1 + c * 18;
    int cy = 16 + r * 8;

    bool isToday = (calMonthOffset == 0 && day == today);

    if (isToday) {
      display.fillRoundRect(cx, cy, 17, 8, 3, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.setTextColor(SSD1306_WHITE);
    }

    char d[4];
    snprintf(d, sizeof(d), "%d", day);
    int w = textWidth(d);
    display.setCursor(cx + (17 - w) / 2, cy + 1);
    display.print(d);
  }

  display.setTextColor(SSD1306_WHITE);
  finishRender();
}

// =====================================================
// FOCUS (POMODORO) ENGINE
// =====================================================

// Days since the epoch. Returns 0 until NTP has set the clock, so a
// failed time sync never wipes the counter.
static uint32_t pomoTodayKey() {
  time_t t = time(nullptr);
  return (t > 1700000000) ? (uint32_t)(t / 86400) : 0;
}

// Flash writes are debounced: a burst of taps only costs one NVS commit.
bool prefsDirty = false;
unsigned long prefsDirtyAt = 0;

void focusSaveStats() {
  prefsDirty = true;
  prefsDirtyAt = millis();
}

// Actually write the "focus" namespace. Called 2 s after the last change,
// and immediately before any restart.
void focusFlushNow() {
  if (!prefsDirty) return;
  prefsDirty = false;

  prefs.begin("focus", false);
  prefs.putUInt("day", pomoDayKey);
  prefs.putUChar("n", pomoDoneToday);
  prefs.putUShort("best", gameBest);
  prefs.putBool("24h", clock24h);
  prefs.putBool("buzz", buzzerEnabled);
  prefs.putBool("qOn", quietHoursEnabled);
  prefs.putUChar("qS", quietStartHour);
  prefs.putUChar("qE", quietEndHour);
  prefs.putUChar("aSlot", alarmSlot);
  prefs.putUChar("tz", tzIndex);
  prefs.putBool("night", nightAutoDim);
  prefs.putBool("rain", rainAlertsEnabled);
  prefs.putBool("eAuto", expressionAuto);
  prefs.putUChar("eInt", expressionIntervalSec);
  prefs.putFloat("wLat", weatherLat);
  prefs.putFloat("wLon", weatherLon);
  prefs.putString("wPlace", weatherPlace);
  prefs.putUInt("calDay", calEventDay);
  prefs.putString("calLbl", calEventLabel);
  prefs.putBytes("hist", &pomoHist, sizeof(pomoHist));

  for (uint8_t i = 0; i < ALARM_SLOTS; i++) {
    char k[8];

    snprintf(k, sizeof(k), "a%uh", i); prefs.putUChar(k, alarms[i].hour);
    snprintf(k, sizeof(k), "a%um", i); prefs.putUChar(k, alarms[i].minute);
    snprintf(k, sizeof(k), "a%ud", i); prefs.putUChar(k, alarms[i].days);
    snprintf(k, sizeof(k), "a%ue", i); prefs.putBool(k, alarms[i].enabled);
    snprintf(k, sizeof(k), "a%uD", i); prefs.putUInt(k, alarms[i].lastDay);
  }

  prefs.end();
}

void focusLoadStats() {
  prefs.begin("focus", true);
  pomoDayKey = prefs.getUInt("day", 0);
  pomoDoneToday = prefs.getUChar("n", 0);
  gameBest = prefs.getUShort("best", 0);
  clock24h = prefs.getBool("24h", true);
  buzzerEnabled = prefs.getBool("buzz", true);
  quietHoursEnabled = prefs.getBool("qOn", true);
  quietStartHour = prefs.getUChar("qS", 22) % 24;
  quietEndHour = prefs.getUChar("qE", 7) % 24;

  alarmSlot = prefs.getUChar("aSlot", 0) % ALARM_SLOTS;
  tzIndex = prefs.getUChar("tz", 0);
  if (tzIndex >= TZ_COUNT) tzIndex = 0;

  nightAutoDim = prefs.getBool("night", true);
  rainAlertsEnabled = prefs.getBool("rain", true);
  expressionAuto = prefs.getBool("eAuto", true);
  expressionIntervalSec = prefs.getUChar("eInt", 0);
  if (expressionIntervalSec > 120) expressionIntervalSec = 120;

  weatherLat = prefs.getFloat("wLat", WEATHER_LAT);
  weatherLon = prefs.getFloat("wLon", WEATHER_LON);
  String wp = prefs.getString("wPlace", WEATHER_LOCATION);
  strlcpy(weatherPlace, wp.length() ? wp.c_str() : WEATHER_LOCATION, sizeof(weatherPlace));

  calEventDay = prefs.getUInt("calDay", 0);

  String lbl = prefs.getString("calLbl", "");
  strlcpy(calEventLabel, lbl.c_str(), sizeof(calEventLabel));

  if (prefs.getBytesLength("hist") == sizeof(pomoHist)) {
    prefs.getBytes("hist", &pomoHist, sizeof(pomoHist));
  }

  for (uint8_t i = 0; i < ALARM_SLOTS; i++) {
    char k[8];

    snprintf(k, sizeof(k), "a%uh", i);
    if (prefs.isKey(k)) alarms[i].hour = prefs.getUChar(k, alarms[i].hour) % 24;

    snprintf(k, sizeof(k), "a%um", i);
    if (prefs.isKey(k)) alarms[i].minute = prefs.getUChar(k, alarms[i].minute) % 60;

    snprintf(k, sizeof(k), "a%ud", i);
    if (prefs.isKey(k)) alarms[i].days = prefs.getUChar(k, alarms[i].days) & 0x7F;

    snprintf(k, sizeof(k), "a%ue", i);
    if (prefs.isKey(k)) alarms[i].enabled = prefs.getBool(k, false);

    snprintf(k, sizeof(k), "a%uD", i);
    if (prefs.isKey(k)) alarms[i].lastDay = prefs.getUInt(k, 0);
  }

  prefs.end();

  uint32_t today = pomoTodayKey();
  if (today != 0 && today != pomoDayKey) {
    pomoDayKey = today;
    pomoDoneToday = 0;
    focusSaveStats();
  }
}

unsigned long pomoRemaining(unsigned long now) {
  if (pomoPhase == POMO_IDLE) return 0;
  if (pomoPaused) return pomoRemainMs;

  long left = (long)(pomoEndMs - now);
  return left > 0 ? (unsigned long)left : 0UL;
}

void pomoStartPhase(PomoPhase phase, unsigned long now) {
  pomoPhase = phase;
  pomoPaused = false;

  unsigned long dur;

  if (phase == POMO_FOCUS) {
    dur = pomoWorkMs;
  } else {
    // Every 4th completed session earns a long break.
    bool longBreak = (pomoDoneToday > 0) && ((pomoDoneToday % 4) == 0);
    dur = longBreak ? pomoLongBreakMs : pomoBreakMs;
  }

  pomoRemainMs = dur;
  pomoEndMs = now + dur;
  screenDirty = true;
}

void pomoToggle(unsigned long now) {
  if (pomoPhase == POMO_IDLE) {
    pomoStartPhase(POMO_FOCUS, now);
  } else if (pomoPaused) {
    pomoPaused = false;
    pomoEndMs = now + pomoRemainMs;
    screenDirty = true;
  } else {
    long left = (long)(pomoEndMs - now);
    pomoRemainMs = left > 0 ? (unsigned long)left : 0UL;
    pomoPaused = true;
    screenDirty = true;
  }
}

void pomoReset(unsigned long now) {
  (void)now;
  pomoPhase = POMO_IDLE;
  pomoPaused = false;
  pomoRemainMs = 0;
  screenDirty = true;
}

// B2 hold on the focus page: jump straight to the other phase.
void pomoSkip(unsigned long now) {
  if (pomoPhase == POMO_IDLE) {
    pomoStartPhase(POMO_FOCUS, now);
  } else if (pomoPhase == POMO_FOCUS) {
    pomoStartPhase(POMO_BREAK, now);
  } else {
    pomoStartPhase(POMO_FOCUS, now);
  }

  screenDirty = true;
  Serial.println("Focus phase skipped");
}

void pomoSetTimes(unsigned long workSec, unsigned long breakSec) {
  if (workSec >= 60UL && workSec <= 7200UL) pomoWorkMs = workSec * 1000UL;
  if (breakSec >= 60UL && breakSec <= 3600UL) pomoBreakMs = breakSec * 1000UL;

  if (pomoPhase == POMO_IDLE) screenDirty = true;
}

// Runs every loop, even when the page is not visible.
void updateFocus(unsigned long now) {
  // Midnight rollover for "sessions today" (checked once a minute)
  static unsigned long lastDayCheck = 0;
  if (elapsed(now, lastDayCheck) >= 60000UL) {
    lastDayCheck = now;

    uint32_t today = pomoTodayKey();
    if (today != 0 && today != pomoDayKey) {
      pomoDayKey = today;
      pomoDoneToday = 0;
      focusSaveStats();
      screenDirty = true;
    }
  }

  if (pomoPhase == POMO_IDLE || pomoPaused) return;

  long left = (long)(pomoEndMs - now);

  if (left > 0) {
    pomoRemainMs = (unsigned long)left;
    return;
  }

  if (pomoPhase == POMO_FOCUS) {
    pomoDoneToday++;

    // Record the session in the 7-day history ring.
    uint32_t key = pomoTodayKey();
    if (key != 0) {
      int idx = (int)(key % 7);
      if (pomoHist.day[idx] != key) {
        pomoHist.day[idx] = key;
        pomoHist.count[idx] = 0;
      }
      if (pomoHist.count[idx] < 255) pomoHist.count[idx]++;
    }

    focusSaveStats();

    Serial.println("Focus session done -> break");
    requestExpression(HAPPY_EYES);
    registerActivity(now);
    buzzerAlert(BEEP_FOCUS, sizeof(BEEP_FOCUS) / sizeof(BEEP_FOCUS[0]));
    pomoStartPhase(POMO_BREAK, now);

    if (currentPage != FOCUS_PAGE) changePage(FOCUS_PAGE);
  } else {
    Serial.println("Break over");
    pomoPhase = POMO_IDLE;
    pomoPaused = false;
    pomoRemainMs = 0;
    requestExpression(NORMAL_EYES);
    buzzerAlert(BEEP_BREAK, sizeof(BEEP_BREAK) / sizeof(BEEP_BREAK[0]));
    screenDirty = true;
  }
}

// =====================================================
// STOPWATCH / TIMER PAGES
// =====================================================

void drawStopwatchPage() {
  display.clearDisplay();

  unsigned long now = millis();
  unsigned long ms = stopwatchElapsed(now);
  unsigned long totalSec = ms / 1000UL;
  unsigned long minutes = totalSec / 60UL;
  unsigned long seconds = totalSec % 60UL;
  unsigned long centis = (ms % 1000UL) / 10UL;

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2);
  display.print("STOPWATCH");

  drawRightChip(126, 0, stopwatchRunning ? "RUN" : "STOP", stopwatchRunning);

  // Seconds dial on the left, digits on the right.
  drawRingGauge(19, 33, 15, 3, (ms % 60000UL) / 60000.0f);

  char big[16];
  snprintf(big, sizeof(big), "%02lu:%02lu", minutes, seconds);
  drawRightText(big, 126, 13, 3);

  char cs[8];
  snprintf(cs, sizeof(cs), ".%02lu", centis);
  drawRightText(cs, 126, 36, 2);

  // After a lap, show last + best for a few seconds instead of the hint.
  if (stopwatchLapCount > 0 && !reached(now, stopwatchLapShownUntil)) {
    char lapTxt[16];
    char bestTxt[16];
    unsigned long lap = stopwatchLapMs[stopwatchLapCount - 1];
    unsigned long best = stopwatchBestLap();

    if (lap < 60000UL) {
      snprintf(lapTxt, sizeof(lapTxt), "LAP %lu.%02lu", lap / 1000UL, (lap % 1000UL) / 10UL);
    } else {
      snprintf(lapTxt, sizeof(lapTxt), "LAP %lu:%02lu", lap / 60000UL, (lap / 1000UL) % 60UL);
    }

    if (best < 60000UL) {
      snprintf(bestTxt, sizeof(bestTxt), "BEST %lu.%02lu", best / 1000UL, (best % 1000UL) / 10UL);
    } else {
      snprintf(bestTxt, sizeof(bestTxt), "BEST %lu:%02lu", best / 60000UL, (best / 1000UL) % 60UL);
    }

    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(2, 56);
    display.print(lapTxt);
    drawRightText(bestTxt, 126, 56);
  } else {
    drawCenteredText(stopwatchRunning ? "TAP STOP  B2 LAP"
                                      : "TAP START  B2 LAP", 56);
  }

  finishRender();
}

void drawTimerPage() {
  display.clearDisplay();

  unsigned long now = millis();

  const char* status =
    (timerState == TIMER_RUNNING) ? "RUN" :
    (timerState == TIMER_PAUSED)  ? "PAUSE" :
    (timerState == TIMER_DONE)    ? "DONE" : "SET";

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2);
  display.print("TIMER");

  drawRightChip(126, 0, status, timerState == TIMER_RUNNING);

  unsigned long ms = timerRemaining(now);
  float frac = (timerState == TIMER_DONE)
                 ? 1.0f
                 : (timerDurationMs ? (float)ms / (float)timerDurationMs : 0.0f);

  drawRingGauge(19, 33, 15, 3, frac);

  if (timerState == TIMER_DONE) {
    // Flash TIME UP / 00:00 so it is hard to miss without a buzzer.
    if ((now / 350UL) & 1UL) {
      drawRightText("TIME UP", 126, 18, 2);
    } else {
      drawRightText("00:00", 126, 13, 3);
    }

    drawCenteredText("TAP RESET  B2 +1M", 56);
    finishRender();
    return;
  }

  unsigned long totalSec = (ms + 999UL) / 1000UL;   // ceil so it starts at the set value
  unsigned long minutes = totalSec / 60UL;
  unsigned long seconds = totalSec % 60UL;

  char big[12];
  snprintf(big, sizeof(big), "%02lu:%02lu", minutes, seconds);
  drawRightText(big, 126, 13, 3);

  unsigned long setSec = timerDurationMs / 1000UL;
  char setLine[20];
  snprintf(setLine, sizeof(setLine), "SET %02lu:%02lu", setSec / 60UL, setSec % 60UL);
  drawRightText(setLine, 126, 36);

  const char* hint =
    (timerState == TIMER_RUNNING) ? "TAP PAUSE  B2 +1M" :
    (timerState == TIMER_PAUSED)  ? "TAP RESUME  B2 +1M" :
                                    "TAP SET  B2 +1M";

  drawCenteredText(hint, 56);

  finishRender();
}

// =====================================================
// FOCUS PAGE
// =====================================================

// Seven tiny bars: oldest on the left, today on the right.
void drawFocusHistory(int x, int y, int h) {
  uint32_t today = pomoTodayKey();
  if (today < 7) return;                 // no clock yet

  uint8_t maxCount = 1;

  for (int i = 0; i < 7; i++) {
    if (pomoHist.count[i] > maxCount) maxCount = pomoHist.count[i];
  }

  const int bw = 7;
  const int gap = 3;

  for (int i = 0; i < 7; i++) {
    uint32_t key = today - (uint32_t)(6 - i);
    int idx = (int)(key % 7);
    uint8_t c = (pomoHist.day[idx] == key) ? pomoHist.count[idx] : 0;

    int bx = x + i * (bw + gap);

    display.drawRect(bx, y, bw, h, SSD1306_WHITE);

    if (c) {
      int bh = (int)((float)c / (float)maxCount * (h - 2)) + 1;
      display.fillRect(bx + 1, y + h - bh, bw - 2, bh, SSD1306_WHITE);
    }
  }
}

void drawFocusPage() {
  display.clearDisplay();

  unsigned long now = millis();
  unsigned long ms = pomoRemaining(now);

  const char* phase =
    (pomoPhase == POMO_IDLE)  ? "READY" :
    (pomoPaused)              ? "PAUSE" :
    (pomoPhase == POMO_FOCUS) ? "WORK" : "BREAK";

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2);
  display.print("FOCUS");

  drawRightChip(126, 0, phase, pomoPhase != POMO_IDLE && !pomoPaused);

  char line[24];
  snprintf(line, sizeof(line), "%u today", (unsigned)pomoDoneToday);

  if (pomoPhase == POMO_IDLE) {
    drawRingGauge(19, 33, 15, 3, 0);
    drawRightText("READY", 126, 14, 3);
    drawRightText(line, 126, 36);
    drawFocusHistory(58, 44, 10);
    drawCenteredText("TAP START  B2 SKIP", 56);
    finishRender();
    return;
  }

  bool longBreak = (pomoPhase == POMO_BREAK) &&
                   (pomoDoneToday > 0) && ((pomoDoneToday % 4) == 0);

  unsigned long dur = (pomoPhase == POMO_FOCUS)
                        ? pomoWorkMs
                        : (longBreak ? pomoLongBreakMs : pomoBreakMs);

  drawRingGauge(19, 33, 15, 3, dur ? (float)ms / (float)dur : 0.0f);

  unsigned long totalSec = (ms + 999UL) / 1000UL;

  char big[12];
  snprintf(big, sizeof(big), "%02lu:%02lu", totalSec / 60UL, totalSec % 60UL);
  drawRightText(big, 126, 13, 3);

  drawRightText(line, 126, 36);
  drawFocusHistory(58, 44, 10);

  drawCenteredText(pomoPaused ? "TAP RESUME  B2 SKIP"
                              : "TAP PAUSE  B2 SKIP", 56);

  finishRender();
}

// =====================================================
// MINI GAME  (tap / press = jump over the cacti)
// =====================================================

// Scroll speed rises with the score: gentle at first, frantic later.
float gameSpeed() {
  float bonus = gameScore * 1.1f;          // +1.1 px/s per point
  if (bonus > 210.0f) bonus = 210.0f;
  return 95.0f + bonus;                    // 95 -> 305 px/s
}

// Seconds between obstacle spawns: wide gaps early, tighter later
// (but never tighter than a jump can clear and land from).
float gameNextGapSec() {
  float base = 1.55f - gameScore * 0.006f;
  if (base < 0.78f) base = 0.78f;
  return base * (0.85f + (esp_random() % 45) / 100.0f);   // x0.85 .. 1.29
}

void gameSpawnObstacle() {
  for (int i = 0; i < GAME_OBSTACLES; i++) {
    if (gameObstacles[i].active) continue;

    unsigned roll = esp_random() % 100;
    if (gameScore > 80 && roll < 22) {        // triple cluster, late game
      gameObstacles[i].w = 19;
      gameObstacles[i].h = 20;
    } else if (gameScore > 25 && roll < 50) { // double cluster, mid game
      gameObstacles[i].w = 13;
      gameObstacles[i].h = 18;
    } else {                                  // single cactus (early game filler)
      gameObstacles[i].w = 7;
      gameObstacles[i].h = 15;
    }

    gameObstacles[i].x = SCREEN_WIDTH + 8;
    gameObstacles[i].active = true;
    return;
  }
}

void gameReset() {
  gameRunning = false;
  gameOver = false;
  gamePaused = false;
  gameScore = 0;
  gameDinoY = GAME_DINO_TOP;
  gameDinoV = 0.0f;
  gameDistance = 0.0f;
  gameLegPx = 0.0f;
  gameSpawnIn = 1.4f;   // breathing room before the first cactus

  for (int i = 0; i < GAME_OBSTACLES; i++) gameObstacles[i].active = false;

  screenDirty = true;
}

void gameStart(unsigned long now) {
  gameReset();
  gameRunning = true;
  gameLastStep = now;
  screenDirty = true;
}

void gameJump(unsigned long now) {
  registerActivity(now);

  if (gamePaused) {             // first jump press also resumes
    gamePaused = false;
    gameLastStep = now;
    screenDirty = true;
  }

  if (!gameRunning) {           // ready screen or game over: start again
    gameStart(now);
    requestExpression(SURPRISED_EYES);
  }

  if (gameDinoY >= GAME_DINO_TOP - 0.5f) {   // grounded only: no double jump
    gameDinoV = -175.0f;
    screenDirty = true;
  }
}

// B2 tap on the game page: pause / resume.
void gameTogglePause(unsigned long now) {
  registerActivity(now);

  if (!gameRunning) {
    gameStart(now);
    return;
  }

  gamePaused = !gamePaused;
  if (!gamePaused) gameLastStep = now;

  screenDirty = true;
  Serial.println(gamePaused ? "Game paused" : "Game resumed");
}

void updateGame(unsigned long now) {
  if (currentPage != GAME_PAGE || !gameRunning || gamePaused) return;
  if (elapsed(now, gameLastStep) < GAME_FRAME_MS) return;

  unsigned long steps = elapsed(now, gameLastStep) / GAME_FRAME_MS;
  if (steps > 3) steps = 3;      // never tunnel through a cactus after a stall
  gameLastStep = now;
  const float dt = GAME_FRAME_MS / 1000.0f;

  for (unsigned long s = 0; s < steps; s++) {
    float speed = gameSpeed();
    gameDistance += speed * dt;
    gameLegPx += speed * dt;

    uint16_t newScore = (uint16_t)(gameDistance / 30.0f);
    if (newScore > gameScore) {
      gameScore = newScore;
      if (gameScore > gameBest) {
        gameBest = gameScore;
        if ((gameBest % 5) == 0) focusSaveStats();   // don't wear out flash
      }
    }

    // Jump arc: gravity 640 px/s^2, launch -175 px/s => ~24 px high, ~0.55 s airtime
    if (gameDinoY < GAME_DINO_TOP - 0.5f || gameDinoV < 0.0f) {
      gameDinoV += 640.0f * dt;
      gameDinoY += gameDinoV * dt;
      if (gameDinoY >= GAME_DINO_TOP) {
        gameDinoY = GAME_DINO_TOP;
        gameDinoV = 0.0f;
      }
    }

    gameSpawnIn -= dt;
    if (gameSpawnIn <= 0.0f) {
      gameSpawnObstacle();
      gameSpawnIn = gameNextGapSec();
    }

    // Move obstacles; collision against a hitbox shrunk inside both sprites
    const int dX0 = GAME_DINO_X + 3, dX1 = GAME_DINO_X + 16;
    const int dY0 = (int)gameDinoY + 4, dY1 = (int)gameDinoY + 21;
    bool hit = false;

    for (int i = 0; i < GAME_OBSTACLES; i++) {
      if (!gameObstacles[i].active) continue;
      gameObstacles[i].x -= speed * dt;

      if (gameObstacles[i].x + gameObstacles[i].w < 0) {
        gameObstacles[i].active = false;
        continue;
      }

      int oX0 = (int)gameObstacles[i].x + 2;
      int oX1 = (int)gameObstacles[i].x + gameObstacles[i].w - 2;
      int oY0 = GAME_GROUND_Y - gameObstacles[i].h;
      if (dX0 < oX1 && dX1 > oX0 && dY0 < GAME_GROUND_Y && dY1 > oY0) hit = true;
    }

    if (hit) {
      gameRunning = false;
      gameOver = true;
      focusSaveStats();
      requestExpression(SURPRISED_EYES);
      Serial.print("Game over, score ");
      Serial.println(gameScore);
      break;
    }
  }

  screenDirty = true;
}

void drawGamePage() {
  display.clearDisplay();

  // Drifting clouds (slow parallax against the run speed)
  for (int i = 0; i < 2; i++) {
    float cx = 150.0f - fmodf(gameDistance * 0.25f + i * 85.0f, 175.0f);
    int ix = (int)cx;
    int iy = 7 + i * 6;
    if (ix > -16) {
      display.fillCircle(ix, iy, 4, SSD1306_WHITE);
      display.fillCircle(ix + 5, iy + 1, 3, SSD1306_WHITE);
      display.fillCircle(ix - 5, iy + 1, 3, SSD1306_WHITE);
    }
  }

  // Ground line, moving dashes and pebbles
  display.drawFastHLine(0, GAME_GROUND_Y, SCREEN_WIDTH, SSD1306_WHITE);
  float dashOff = fmodf(gameDistance, 12.0f);
  for (float x = -dashOff; x < SCREEN_WIDTH; x += 12.0f) {
    display.fillRect((int)x, GAME_GROUND_Y + 3, 5, 1, SSD1306_WHITE);
  }
  float pebOff = fmodf(gameDistance, 37.0f);
  for (float x = -pebOff; x < SCREEN_WIDTH; x += 37.0f) {
    int seg = (int)((gameDistance + x) / 37.0f);
    int px = (int)x + ((seg * 5) % 9);
    int py = GAME_GROUND_Y + 2 + ((seg * 7) % 4);
    display.fillRect(px, py, 3, 1, SSD1306_WHITE);
  }

  // Cacti
  for (int i = 0; i < GAME_OBSTACLES; i++) {
    if (!gameObstacles[i].active) continue;
    int ox = (int)gameObstacles[i].x;
    int ow = gameObstacles[i].w;
    int oh = gameObstacles[i].h;
    if (ox > SCREEN_WIDTH || ox + ow < 0) continue;

    int cols = (ow >= 19) ? 3 : (ow >= 13) ? 2 : 1;
    int clusterW = cols * 5 + (cols - 1) * 2;
    int startX = ox + (ow - clusterW) / 2;
    for (int c = 0; c < cols; c++) {
      int colH = oh;
      if (cols == 3 && c != 1) colH = oh - 3;
      if (cols == 2 && c == 1) colH = oh - 2;
      display.fillRoundRect(startX + c * 7, GAME_GROUND_Y - colH, 5, colH, 2,
                            SSD1306_WHITE);
    }
  }

  // The dino: tail, body, head, tiny arm, eye, and a 2-frame run cycle
  {
    int dy = iround(gameDinoY);
    int dx = GAME_DINO_X;
    bool airborne = gameDinoY < GAME_DINO_TOP - 0.5f;
    bool frame = ((int)(gameLegPx / 6.0f) % 2) != 0;

    display.fillRect(dx - 2, dy + 9, 4, 4, SSD1306_WHITE);          // tail tip
    display.fillRect(dx + 1, dy + 8, 4, 6, SSD1306_WHITE);          // tail base
    display.fillRoundRect(dx + 3, dy + 7, 13, 11, 3, SSD1306_WHITE);  // body
    display.fillRoundRect(dx + 10, dy, 9, 9, 2, SSD1306_WHITE);     // head/snout
    display.fillRect(dx + 13, dy + 12, 4, 2, SSD1306_WHITE);        // tiny arm
    display.fillRect(dx + 15, dy + 3, 2, 2, SSD1306_BLACK);         // eye

    if (airborne) {                                                  // legs tucked
      display.fillRect(dx + 5, dy + 17, 3, 4, SSD1306_WHITE);
      display.fillRect(dx + 11, dy + 17, 3, 4, SSD1306_WHITE);
    } else if (frame) {
      display.fillRect(dx + 11, dy + 16, 3, 6, SSD1306_WHITE);
      display.fillRect(dx + 11, dy + 20, 5, 2, SSD1306_WHITE);
      display.fillRect(dx + 5, dy + 16, 3, 4, SSD1306_WHITE);
    } else {
      display.fillRect(dx + 5, dy + 16, 3, 6, SSD1306_WHITE);
      display.fillRect(dx + 5, dy + 20, 5, 2, SSD1306_WHITE);
      display.fillRect(dx + 11, dy + 16, 3, 4, SSD1306_WHITE);
    }
  }

  // HUD: best (left), score (right, zero-padded like the original)
  char s[16];
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (gameBest > 0) {
    snprintf(s, sizeof(s), "HI %u", (unsigned)gameBest);
    display.setCursor(2, 2);
    display.print(s);
  }
  snprintf(s, sizeof(s), "%05u", (unsigned)gameScore);
  display.setCursor(SCREEN_WIDTH - 31, 2);
  display.print(s);

  if (!gameRunning && !gameOver) {
    drawCenteredText("DINO RUN", 4, 2);
    drawCenteredText("TAP TO JUMP", 32);
    drawCenteredText("HOLD TO EXIT", 44);
  }

  if (gamePaused) {
    display.fillRoundRect(33, 24, 62, 16, 4, SSD1306_WHITE);
    display.setTextSize(1);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(42, 28);
    display.print("PAUSED");
    display.setTextColor(SSD1306_WHITE);
  }

  if (gameOver) {
    display.fillRoundRect(22, 8, 84, 40, 4, SSD1306_WHITE);
    display.setTextSize(1);
    display.setTextColor(SSD1306_BLACK);

    snprintf(s, sizeof(s), "GAME OVER");
    display.setCursor(64 - textWidth(s, 1) / 2, 12);
    display.print(s);
    snprintf(s, sizeof(s), "SCORE %05u", (unsigned)gameScore);
    display.setCursor(64 - textWidth(s, 1) / 2, 22);
    display.print(s);
    snprintf(s, sizeof(s), "BEST %05u", (unsigned)gameBest);
    display.setCursor(64 - textWidth(s, 1) / 2, 32);
    display.print(s);
    snprintf(s, sizeof(s), "TAP TO RETRY");
    display.setCursor(64 - textWidth(s, 1) / 2, 42);
    display.print(s);

    display.setTextColor(SSD1306_WHITE);
  }

  finishRender();
}

// The game is the last page, so leaving it wraps around to the eyes.
void gameLeave() {
  gameRunning = false;

  // A page wipe in progress would make changePage() ignore the request
  transitionActive = false;

  changePage(EYES_PAGE);
  requestExpression(NORMAL_EYES);
  Serial.println("Game hold -> eyes");
}

int wifiLevel(int rssi) {
  if (rssi >= -55) return 4;
  if (rssi >= -67) return 3;
  if (rssi >= -75) return 2;
  if (rssi >= -85) return 1;
  return 0;
}

void drawWiFiPage() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Setup portal takes over the page so the AP name, password and IP are
  // always visible while it is on.
  if (wifiApActive) {
    display.setCursor(2, 2);
    display.print("SETUP PORTAL");
    drawRightChip(126, 0, "ON", true);

    display.drawRoundRect(2, 14, 124, 26, 6, SSD1306_WHITE);

    display.setCursor(8, 18);
    display.print(WIFI_SETUP_AP_SSID);

    display.setCursor(8, 30);
    display.print("PW ");
    display.print(wifiApPass);

    display.setCursor(2, 44);
    display.print("http://192.168.4.1");

    drawRightText("HOLD 10s TO FORGET", 126, 54);

    finishRender();
    return;
  }

  display.setCursor(2, 2);
  display.print("WI-FI");

  if (!wifiConfigured()) {
    drawCenteredText("NOT SET UP", 18, 2);
    drawCenteredText("Hold 3s for setup", 42);
    drawCenteredText("Hold 10s to forget", 54);
    finishRender();
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    drawCenteredText("CONNECTING", 14, 2);

    // A slow sweeping bar instead of a frozen "..." so it looks alive.
    float phase = (millis() % 1600UL) / 1600.0f;
    drawBar(24, 36, 80, 5, phase);

    drawCenteredText("Hold 3s for setup", 52);
    finishRender();
    return;
  }

  drawRightChip(126, 0, "ONLINE", true);

  char ssid[21];
  strlcpy(ssid, WiFi.SSID().c_str(), sizeof(ssid));

  if (strlen(ssid) <= 10) {
    display.setTextSize(2);
    display.setCursor(2, 14);
    display.print(ssid);
  } else {
    display.setTextSize(1);
    display.setCursor(2, 16);
    display.print(ssid);
  }

  display.setTextSize(1);
  display.setCursor(2, 32);
  display.print("IP ");
  display.print(WiFi.localIP());

  int rssi = WiFi.RSSI();
  int level = wifiLevel(rssi);

  char rline[20];
  snprintf(rline, sizeof(rline), "RSSI %d dBm", rssi);

  display.setCursor(2, 43);
  display.print(rline);

  const char* quality =
    (level >= 4) ? "GREAT" :
    (level == 3) ? "GOOD" :
    (level == 2) ? "FAIR" :
    (level == 1) ? "WEAK" : "POOR";

  drawRightText(quality, 126, 43);
  drawSignalMeter(2, 54, 124, 6, level);

  finishRender();
}

void drawWeatherPage() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Snapshot the runtime location name; keep it short enough for one line.
  char place[22];
  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  strlcpy(place, weatherPlace, sizeof(place));
  xSemaphoreGive(weatherMutex);

  display.setCursor(2, 2);
  display.print(place);

  if (!wifiConfigured()) {
    drawCenteredText("NOT SET UP", 22, 2);
    drawCenteredText("Hold 3s for setup", 46);
    finishRender();
    return;
  }

  // Take a consistent snapshot of the shared data
  WeatherData w;
  bool valid;
  char err[24];

  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  w = weather;
  valid = weatherValid;
  strlcpy(err, weatherError, sizeof(err));
  xSemaphoreGive(weatherMutex);

  bool loading = weatherLoading;

  if (!valid) {
    if (WiFi.status() != WL_CONNECTED) {
      drawCenteredText("CONNECTING", 22, 2);
    } else if (err[0] != '\0' && !loading) {
      drawCenteredText("NO WEATHER", 22, 2);

      // Keep the reason inside the 128 px line: a centered string wider
      // than the panel makes Adafruit GFX wrap its last chars onto the next
      // row. 21 characters is the safe limit at text size 1.
      char errLine[22];
      strlcpy(errLine, err, sizeof(errLine));
      drawCenteredText(errLine, 46);
    } else {
      drawCenteredText("LOADING...", 22, 2);
    }

    finishRender();
    return;
  }

  if (loading) drawRightChip(126, 0, "SYNC", false);
  else if (err[0] != '\0') drawRightChip(126, 0, "OLD", false);
  else drawRightChip(126, 0, "LIVE", true);

  drawWeatherIcon(w.code, 2, 14, 2, w.isDay);

  // Big temperature, with a small unit so the number stays dominant.
  char tbuf[10];
  snprintf(tbuf, sizeof(tbuf), "%d", (int)lroundf(w.temp));

  display.setTextSize(4);
  int tw = textWidth(tbuf, 4);
  display.setCursor(36, 10);
  display.print(tbuf);

  display.setTextSize(2);
  display.setCursor(36 + tw + 2, 14);
  display.print("C");

  char desc[16];
  strlcpy(desc, weatherDescription(w.code), sizeof(desc));

  display.setTextSize(1);
  display.setCursor(36, 44);
  display.print(desc);

  char feels[12];
  snprintf(feels, sizeof(feels), "FEELS %d", (int)lroundf(w.feels));
  display.setCursor(2, 55);
  display.print(feels);

  char hum[10];
  snprintf(hum, sizeof(hum), "RH %d%%", (int)lroundf(w.humidity));
  display.setCursor(58, 55);
  display.print(hum);

  char wind[10];
  snprintf(wind, sizeof(wind), "W %d", (int)lroundf(w.wind));
  drawRightText(wind, 126, 55);

  finishRender();
}

void drawForecastPage() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(2, 2);
  display.print("FORECAST");

  if (!wifiConfigured()) {
    drawCenteredText("NOT SET UP", 24, 2);
    finishRender();
    return;
  }

  WeatherData w;
  bool valid;
  bool loading = weatherLoading;

  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  w = weather;
  valid = weatherValid;
  xSemaphoreGive(weatherMutex);

  if (!valid) {
    drawCenteredText(loading ? "LOADING..." : "NO DATA", 24, 2);
    finishRender();
    return;
  }

  if (!w.forecastValid) {
    drawCenteredText("FORECAST UNAVAILABLE", 26);
    finishRender();
    return;
  }

  char aqi[14];

  if (w.aqi >= 0) snprintf(aqi, sizeof(aqi), "AQI %d", w.aqi);
  else strlcpy(aqi, "AQI --", sizeof(aqi));

  drawRightChip(126, 0, aqi, w.aqi >= 0 && w.aqi <= 100);

  // Real weekday names when the clock is set; otherwise neutral labels.
  char labels[3][5];
  struct tm t;

  if (getTimeNow(t)) {
    for (int i = 0; i < 3; i++) {
      struct tm d = t;
      d.tm_mday += i + 1;
      d.tm_isdst = -1;
      mktime(&d);
      strftime(labels[i], sizeof(labels[i]), "%a", &d);
    }
  } else {
    strlcpy(labels[0], "TMR", sizeof(labels[0]));
    strlcpy(labels[1], "+2", sizeof(labels[1]));
    strlcpy(labels[2], "+3", sizeof(labels[2]));
  }

  const int rowY[3] = { 11, 28, 45 };

  for (int i = 0; i < 3; i++) {
    const DayForecast &d = w.fc[i];
    int y = rowY[i];

    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(2, y + 3);
    display.print(labels[i]);

    drawWeatherIcon(d.code, 24, y, 1, true);

    char temps[16];
    snprintf(temps, sizeof(temps), "H%d L%d", (int)lroundf(d.tmax), (int)lroundf(d.tmin));
    display.setCursor(42, y + 3);
    display.print(temps);

    char rain[8];
    snprintf(rain, sizeof(rain), "%d%%", (int)lroundf(d.rain));
    drawRightText(rain, 126, y + 3);
  }

  finishRender();
}

void drawMotionPage() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(2, 2);
  display.print(imuName);

  if (!mpuAvailable) {
    drawCenteredText("NO SENSOR", 22, 2);
    drawCenteredText("Check the I2C wiring", 46);
    finishRender();
    return;
  }

  if (!motionValid) {
    drawCenteredText("READING...", 24, 2);
    finishRender();
    return;
  }

  drawRightChip(126, 0, "LIVE", true);

  // Bubble level: the dot is the current tilt, the ring is the case.
  const int cx = 27, cy = 36, r = 20;

  display.drawCircle(cx, cy, r, SSD1306_WHITE);
  drawDottedCircle(cx, cy, r - 4);

  display.drawFastHLine(cx - 4, cy, 9, SSD1306_WHITE);
  display.drawFastVLine(cx, cy - 4, 9, SSD1306_WHITE);

  int dx = constrain(iround(tiltRoll * 0.9f), -(r - 6), r - 6);
  int dy = constrain(iround(tiltPitch * 0.9f), -(r - 6), r - 6);

  display.drawCircle(cx + dx, cy + dy, 4, SSD1306_WHITE);
  display.fillCircle(cx + dx, cy + dy, 2, SSD1306_WHITE);

  char buf[12];

  display.setCursor(54, 10);
  display.print("ROLL");
  snprintf(buf, sizeof(buf), "%d", (int)lroundf(tiltRoll));
  drawRightText(buf, 126, 17, 2);

  display.setCursor(54, 36);
  display.print("PITCH");
  snprintf(buf, sizeof(buf), "%d", (int)lroundf(tiltPitch));
  drawRightText(buf, 126, 43, 2);

  finishRender();
}

// Battery gauge helper. Returns -1 when the feature is compiled out.
int batteryPercent() {
#ifdef ENABLE_BATTERY
  uint32_t mv = analogReadMilliVolts(BATTERY_ADC_PIN);
  float volts = (mv / 1000.0f) * BATTERY_DIVIDER;

  // 3.0 V = empty, 4.2 V = full (single-cell Li-ion).
  int pct = (int)((volts - 3.0f) / 1.2f * 100.0f);
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return pct;
#else
  return -1;
#endif
}

void drawSystemPage() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(2, 2);
  display.print("SYSTEM");

  char chip[14];
#ifdef ENABLE_BATTERY
  snprintf(chip, sizeof(chip), "BAT %d%%", batteryPercent());
#else
  bool online = (WiFi.status() == WL_CONNECTED);
  if (online) snprintf(chip, sizeof(chip), "RSSI %d", WiFi.RSSI());
  else strlcpy(chip, "NO WIFI", sizeof(chip));
#endif
  drawRightText(chip, 126, 2);

  unsigned long uptime = millis() / 1000;
  unsigned long hours = uptime / 3600;
  unsigned long minutes = (uptime % 3600) / 60;
  unsigned long seconds = uptime % 60;

  char heap[12];
  snprintf(heap, sizeof(heap), "%uK", (unsigned)(ESP.getFreeHeap() / 1024));

  char minHeap[12];
  snprintf(minHeap, sizeof(minHeap), "%uK", (unsigned)(ESP.getMinFreeHeap() / 1024));

  char up[14];
  snprintf(up, sizeof(up), "%02lu:%02lu:%02lu", hours % 100, minutes, seconds);

  // On-die chip sensor, not room temperature. Handy for spotting a hot
  // enclosure or a busy loop, and labelled "CHIP" so nobody reads it as ambient.
  char chipC[10];
  snprintf(chipC, sizeof(chipC), "%dC", (int)lroundf(temperatureRead()));

  drawStatCard(2, 10, 61, 26, "FREE HEAP", heap);
  drawStatCard(65, 10, 61, 26, "MIN HEAP", minHeap);
  drawStatCard(2, 37, 61, 26, "UPTIME", up, 1);
  drawStatCard(65, 37, 61, 26, "CHIP", chipC);

  finishRender();
}

// =====================================================
// ON-DEVICE SETTINGS OVERLAY (B1 + B2)
// =====================================================

void drawSettingsMenu() {
  menuDirty = false;
  lastScreenRefresh = millis();

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(2, 2);
  display.print("SETTINGS");
  drawRightChip(126, 0, "2X NEXT");

  const char* labels[6] = { "BRIGHTNESS", "CLOCK", "BUZZER", "QUIET", "TIMEZONE", "EXIT" };
  char values[6][10];

  snprintf(values[0], sizeof(values[0]), "%d%%", brightnessPercent());
  strlcpy(values[1], clock24h ? "24H" : "12H", sizeof(values[1]));
  strlcpy(values[2], buzzerEnabled ? "ON" : "OFF", sizeof(values[2]));
  snprintf(values[3], sizeof(values[3]), "%u-%u",
           (unsigned)quietStartHour, (unsigned)quietEndHour);
  strlcpy(values[4], TZ_TABLE[tzIndex].label, sizeof(values[4]));
  strlcpy(values[5], ">", sizeof(values[5]));

  for (int i = 0; i < 6; i++) {
    int y = 9 + i * 8;
    bool selected = (i == menuIndex);

    if (selected) {
      display.fillRoundRect(2, y, 124, 8, 3, SSD1306_WHITE);
    }

    display.setTextColor(selected ? SSD1306_BLACK : SSD1306_WHITE);

    display.setCursor(7, y + 1);
    display.print(labels[i]);

    int vw = textWidth(values[i], 1);
    display.setCursor(120 - vw, y + 1);
    display.print(values[i]);
  }

  display.setTextColor(SSD1306_WHITE);
  drawCenteredText("1X CHANGE HOLD EXIT", 57);

  finishRender();
}

void closeSettingsMenu() {
  menuActive = false;
  menuDirty = false;
  screenDirty = true;
  eyesDirty = true;
  lastScreenRefresh = 0;

  button2TapPending = false;
  button2DoubleCandidate = false;
  b1TapCount = 0;

  Serial.println("Settings closed");
}

void openSettingsMenu(unsigned long now) {
  menuActive = true;
  menuIndex = 0;
  menuDirty = true;

  // Swallow the B1 press that was part of the chord.
  menuB1DownAt = buttonDownAt;
  menuB1Handled = true;

  button2TapPending = false;
  button2DoubleCandidate = false;

  registerActivity(now);
  screenDirty = true;

  Serial.println("Settings menu");
}

void menuNext() {
  menuIndex = (menuIndex + 1) % 6;
  menuDirty = true;
  registerActivity(millis());
}

void menuActivate() {
  registerActivity(millis());

  if (menuIndex == 0) {
    // Brightness: snap up to the next 20 % step, then wrap to 20 %.
    int pct = brightnessPercent();
    pct = ((pct / 20) + 1) * 20;
    if (pct > 100) pct = 20;

    userContrast = (uint8_t)((pct * 255 + 50) / 100);
    applyContrast();
    markSettingsDirty();
    menuDirty = true;

    Serial.print("Brightness ");
    Serial.print(pct);
    Serial.println("%");
  } else if (menuIndex == 1) {
    clock24h = !clock24h;
    focusSaveStats();
    menuDirty = true;
    screenDirty = true;

    Serial.print("Clock ");
    Serial.println(clock24h ? "24H" : "12H");
  } else if (menuIndex == 2) {
    buzzerEnabled = !buzzerEnabled;
    buzzerStop();               // cut anything mid-beep
    focusSaveStats();           // remembered across reboots
    menuDirty = true;

    Serial.print("Buzzer ");
    Serial.println(buzzerEnabled ? "ON" : "OFF");

    // Unmuting plays a short confirmation so you know it worked.
    if (buzzerEnabled) {
      buzzerStart(BEEP_DOUBLE, sizeof(BEEP_DOUBLE) / sizeof(BEEP_DOUBLE[0]));
    }
  } else if (menuIndex == 3) {
    quietHoursEnabled = !quietHoursEnabled;
    focusSaveStats();
    menuDirty = true;

    Serial.print("Quiet hours ");
    Serial.print(quietHoursEnabled ? "ON " : "OFF ");
    Serial.print(quietStartHour);
    Serial.print("-");
    Serial.println(quietEndHour);
  } else if (menuIndex == 4) {
    tzIndex = (uint8_t)((tzIndex + 1) % TZ_COUNT);
    applyTimezone();
    focusSaveStats();
    focusFlushNow();   // commit at once: a reset in the next 2 s must not revert the zone
    menuDirty = true;

    Serial.print("Timezone ");
    Serial.println(TZ_TABLE[tzIndex].label);
  } else {
    closeSettingsMenu();
  }
}

// =====================================================
// PAGE MANAGEMENT
// =====================================================

void changePage(ScreenPage page, bool animate) {
  if (page == currentPage) return;

  // A new request interrupts an in-flight wipe instead of being dropped.
  // Rapid taps used to be ignored for the full wipe.
  // The code below restarts the transition with a fresh snapshot.

  // Remember where we were so B2 double-tap can bounce between
  // the eyes and the last info page.
  if (currentPage == EYES_PAGE && page != EYES_PAGE && page != GAME_PAGE) {
    lastInfoPage = page;
  }

  if (animate) {
    transitionActive = true;
    transitionStart = millis();
    transitionSnapshotValid = false;   // capture a fresh page for the wipe
  } else {
    // Correction moves (a double-tap's "back") snap instead of wiping twice.
    transitionActive = false;
    transitionSnapshotValid = false;
  }

  currentPage = page;
  screenDirty = true;

  if (page == GAME_PAGE) {
    gameReset();          // start on the "tap to play" screen
  }

  if (page == EYES_PAGE) {
    // Coming back to the eyes: reset blink state, apply any queued face
    blinkState = BLINK_IDLE;
    lidOpen = 1.0f;
    doubleBlinkPending = false;

    if (expressionChangePending) {
      currentExpression = pendingExpression;
      expressionChangePending = false;
    }

    scheduleNextBlink(millis());
    lastAnimMicros = micros();
    eyesDirty = true;
  }

  Serial.print("Page: ");
  Serial.println(pageNames[page]);
}

void renderCurrentPage() {
  unsigned long t0 = micros();

  screenDirty = false;   // cleared first so an update arriving mid-draw isn't lost
  lastScreenRefresh = millis();

  switch (currentPage) {
    case EYES_PAGE:      eyesDirty = true;      break;
    case CLOCK_PAGE:     drawClockPage();       break;
    case ALARM_PAGE:     drawAlarmPage();       break;
    case CALENDAR_PAGE:  drawCalendarPage();    break;
    case STOPWATCH_PAGE: drawStopwatchPage();   break;
    case TIMER_PAGE:     drawTimerPage();       break;
    case FOCUS_PAGE:     drawFocusPage();       break;
    case GAME_PAGE:      drawGamePage();        break;
    case WIFI_PAGE:      drawWiFiPage();        break;
    case WEATHER_PAGE:   drawWeatherPage();     break;
    case FORECAST_PAGE:  drawForecastPage();    break;
    case MATRIX_PAGE:    drawMatrixPage();      break;
    case MOTION_PAGE:    drawMotionPage();      break;
    case SYSTEM_PAGE:    drawSystemPage();      break;
    default: break;
  }

  renderTimeUs = micros() - t0;
}

void updateInfoPage(unsigned long now) {
  // During a wipe, replay the captured page instead of re-rendering it.
  if (transitionActive && renderTransitionFast(now)) {
    screenDirty = false;
    lastScreenRefresh = now;
    return;
  }

  if (currentPage == CLOCK_PAGE) {
    // Redraw exactly when the second changes instead of on a guess
    time_t t = time(nullptr);

    if (t != lastClockSecond) {
      lastClockSecond = t;
      screenDirty = true;
    }
  }

  // Force redraws during page transitions
  if (transitionActive) screenDirty = true;

  // The canvas engine flags when the picture changed
  if (currentPage == MATRIX_PAGE && matrixDirty) screenDirty = true;

  unsigned long interval = 1000UL;

  if (currentPage == MOTION_PAGE) {
    interval = 100UL;
  } else if (currentPage == CLOCK_PAGE) {
    interval = 30000UL;
  } else if (currentPage == ALARM_PAGE) {
    interval = alarmRinging ? 250UL : 1000UL;
  } else if (currentPage == CALENDAR_PAGE) {
    interval = 30000UL;                 // the highlight only moves at midnight
  } else if (currentPage == STOPWATCH_PAGE) {
    interval = stopwatchRunning ? 50UL : 500UL;
  } else if (currentPage == TIMER_PAGE) {
    interval = (timerState == TIMER_RUNNING || timerState == TIMER_DONE) ? 100UL : 500UL;
  } else if (currentPage == FOCUS_PAGE) {
    interval = (pomoPhase != POMO_IDLE && !pomoPaused) ? 250UL : 1000UL;
  } else if (currentPage == GAME_PAGE) {
    interval = GAME_FRAME_MS;
  } else if (currentPage == FORECAST_PAGE) {
    interval = 5000UL;
  } else if (currentPage == WIFI_PAGE) {
    // Smooth sweep on the "connecting" screen, calm once it is settled
    interval = (wifiApActive || WiFi.status() == WL_CONNECTED) ? 1000UL : 150UL;
  }

  if (screenDirty || elapsed(now, lastScreenRefresh) >= interval) {
    renderCurrentPage();
  }
}

// =====================================================
// POWER SAVING
// =====================================================

void registerActivity(unsigned long now) {
  lastActivity = now;

  if (autoSleeping) {
    autoSleeping = false;

    // Let the weather face come back after waking up
    lastWeatherExpression = -1;

    if (currentPage == EYES_PAGE) {
      requestExpression(NORMAL_EYES);
    }

    eyesDirty = true;
    Serial.println("Woke from auto-sleep");
  }

  if (displayDimmed) {
    displayDimmed = false;
    displayBlanked = false;
    screenDirty = true;            // panel was blank; draw a fresh frame
    display.ssd1306_command(SSD1306_SETCONTRAST);
    // At night, wake to a softer level instead of full blast.
    display.ssd1306_command(nightDimActive
                             ? (uint8_t)(userContrast / 3)
                             : userContrast);
    Serial.println("Display brightness restored");
  }
}

void updatePowerSaving(unsigned long now) {
  unsigned long idle = elapsed(now, lastActivity);

  // Fall asleep only when the eyes can actually do it: on the eyes page,
  // no reaction playing, no face change queued. Otherwise try again next loop.
  if (!autoSleeping &&
      idle >= SLEEP_AFTER_MS &&
      currentPage == EYES_PAGE &&
      currentReaction == NO_REACTION &&
      !expressionChangePending) {

    autoSleeping = true;
    requestExpression(SLEEPY_EYES);
    Serial.println("Auto-sleeping (idle)");
  }

  // Night auto-dim: when the API says it is dark outside, dim sooner
  // and to a readable level (not black) so the clock is still visible.
  // The weather mutex is shared with the fetch task, so sample it once a
  // second instead of locking it on every ~1 ms loop iteration.
  static unsigned long lastNightCheck = 0;
  static bool nightCached = false;

  if (elapsed(now, lastNightCheck) >= 1000UL) {
    lastNightCheck = now;
    nightCached = false;

    if (nightAutoDim && weatherValid) {
      xSemaphoreTake(weatherMutex, portMAX_DELAY);
      nightCached = !weather.isDay;
      xSemaphoreGive(weatherMutex);
    }
  }

  bool night = nightCached;

  unsigned long dimAfter = night ? 20000UL : DIM_AFTER_MS;
  nightDimActive = night;

  // Dim the OLED after a period of inactivity
  if (!displayDimmed && idle >= dimAfter) {
    displayDimmed = true;

    uint8_t contrast = night ? 0x08 : 0x00;
    displayBlanked = (contrast == 0);

    display.ssd1306_command(SSD1306_SETCONTRAST);
    display.ssd1306_command(contrast);

    Serial.println(night ? "Display night-dimmed" : "Display dimmed (idle)");
  }
}

// =====================================================
// INPUT HANDLING
// =====================================================

// A held touch on the eyes page is a head rub. The face switches to a
// blissful pose with floating hearts and a soft purr until the finger lifts.
void startPetting(unsigned long now) {
  if (pettingActive) return;

  pettingActive = true;
  lastPurrAt = now;

  setReaction(PETTED_REACTION, 600000UL);   // held; cleared on release
  buzzerPlay(BEEP_PURR, sizeof(BEEP_PURR) / sizeof(BEEP_PURR[0]));

  Serial.println("Petting");
}

void stopPetting(unsigned long now) {
  if (!pettingActive) return;

  pettingActive = false;
  currentReaction = NO_REACTION;
  requestExpression(prePetExpression);

  lastManualExpressionChange = now;
  weatherExpressionActive = false;
  markWeatherSuggestionConsumed();

  eyesDirty = true;
  Serial.println("Petting done");
}

void handleTouch(unsigned long now) {
  // The settings overlay is button-only; ignore the touch pad while it is up.
  if (menuActive) return;

  bool raw = readTouchRaw();

  if (raw != lastTouchRaw) {
    lastTouchRaw = raw;
    touchChangedAt = now;
  }

  if (elapsed(now, touchChangedAt) < DEBOUNCE_MS) return;

  // ----- edge (press / release) -----
  if (raw != stableTouch) {
    stableTouch = raw;

    if (stableTouch) {
      touchPressSeen = true;
      touchDownAt = now;
      touchHoldHandled = false;
      touchSuppressed = false;

      // If the device was asleep/dimmed, the first touch only wakes it up
      bool wasAsleep = autoSleeping || displayDimmed;
      registerActivity(now);

      if (wasAsleep) {
        touchSuppressed = true;
        return;
      }

      // A ringing alarm eats the touch: a tap snoozes it.
      if (alarmRinging) {
        alarmSnooze(now);
        touchSuppressed = true;
        return;
      }

      // The game eats the touch: one tap = one jump
      if (currentPage == GAME_PAGE) {
        gameJump(now);
        touchSuppressed = true;
        return;
      }

      // Stopwatch / timer / focus / alarm / calendar act on release (tap)
      // or after a hold, so a hold does not first trigger the tap action.
      if (currentPage == STOPWATCH_PAGE || currentPage == TIMER_PAGE ||
          currentPage == FOCUS_PAGE || currentPage == ALARM_PAGE ||
          currentPage == CALENDAR_PAGE) return;

      // On the canvas page a touch cycles Draw -> Text -> animations -> Draw
      if (currentPage == MATRIX_PAGE) {
        matrixCycleNext();
        return;
      }

      // A touch cancels shake / curious reactions
      if (currentReaction != NO_REACTION) {
        currentReaction = NO_REACTION;
        eyesDirty = true;
      }

      // Remember the face we had before this touch so a long petting hold can
      // restore it when the finger lifts.
      prePetExpression = expressionChangePending ? pendingExpression : currentExpression;
      pettingActive = false;

      // Cycle from the *pending* face if one is queued, so quick taps keep advancing
      Expression base = expressionChangePending ? pendingExpression : currentExpression;
      Expression next = (Expression)((base + 1) % EXPRESSION_COUNT);

      requestExpression(next);

      // A manual pick stops the auto rotation until Auto is re-enabled.
      expressionAuto = false;
      focusSaveStats();

      // Record the manual change so weather doesn't override it for 60 s
      lastManualExpressionChange = now;
      weatherExpressionActive = false;
      markWeatherSuggestionConsumed();

      Serial.print("Touch -> ");
      Serial.println(expressionNames[next]);

      // Touching from another page brings you back to the eyes
      changePage(EYES_PAGE);

    } else {
      // A TTP223 can boot HIGH and settle LOW. That is not a finger lifting,
      // so ignore a release that has no matching press; otherwise every boot
      // looked like a tap (face changed, Auto switched off, back to eyes).
      if (!touchPressSeen) {
        touchHoldHandled = false;
        touchSuppressed = false;
        return;
      }
      touchPressSeen = false;

      // Lifting the finger ends a petting session and restores the face.
      stopPetting(now);

      // Release: a short tap on the stopwatch/timer pages
      if (!touchHoldHandled && !touchSuppressed) {
        if (currentPage == STOPWATCH_PAGE) {
          stopwatchToggle(now);
        } else if (currentPage == TIMER_PAGE) {
          timerTapAction(now);
        } else if (currentPage == FOCUS_PAGE) {
          pomoToggle(now);
        } else if (currentPage == ALARM_PAGE) {
          alarmAdjust(1);
          Serial.print("Alarm ");
          Serial.print(currentAlarm().hour);
          Serial.print(":");
          Serial.println(currentAlarm().minute);
        } else if (currentPage == CALENDAR_PAGE) {
          calShiftMonth(1);
          Serial.print("Calendar +1 -> ");
          Serial.println(calMonthOffset);
        }
      }

      touchHoldHandled = false;
      touchSuppressed = false;
    }
    return;
  }

  // ----- hold while the finger stays down -----

  // On the game page a tap jumps and a long hold leaves the game.
  // Nothing else on that page uses the touch, so consume it here.
  if (currentPage == GAME_PAGE) {
    if (stableTouch && touchPressSeen && !touchHoldHandled &&
        elapsed(now, touchDownAt) >= GAME_EXIT_HOLD_MS) {
      touchHoldHandled = true;
      gameLeave();
    }
    return;
  }

  if (stableTouch && touchPressSeen && !touchHoldHandled && !touchSuppressed) {
    unsigned long held = elapsed(now, touchDownAt);

    if (currentPage == EYES_PAGE) {
      // Held touch on the face is a head rub.
      if (held >= PET_HOLD_MS) {
        touchHoldHandled = true;
        startPetting(now);
      }
    } else if (held >= TOUCH_HOLD_MS) {
      touchHoldHandled = true;

      if (currentPage == STOPWATCH_PAGE) {
        stopwatchReset();
        Serial.println("Stopwatch reset");
      } else if (currentPage == TIMER_PAGE) {
        timerHoldAction(now);
        Serial.println("Timer hold");
      } else if (currentPage == FOCUS_PAGE) {
        pomoReset(now);
        Serial.println("Focus stopped");
      } else if (currentPage == ALARM_PAGE) {
        alarmNextField();
        Serial.print("Alarm field: ");
        Serial.println(alarmField == 0 ? "HOUR" : "MINUTE");
      } else if (currentPage == CALENDAR_PAGE) {
        calJumpToToday();
        Serial.println("Calendar -> today");
      }
    }
  }

  // Keep the face awake and the purr going for as long as it is held.
  if (pettingActive) {
    registerActivity(now);

    if (elapsed(now, lastPurrAt) >= 1400) {
      lastPurrAt = now;
      buzzerPlay(BEEP_PURR, sizeof(BEEP_PURR) / sizeof(BEEP_PURR[0]));
    }
  }
}

// =====================================================
// SECOND BUTTON + SETTINGS GESTURES
// =====================================================

void weatherRequestNow() {
  nextWeatherAttempt = millis();
  screenDirty = true;
  Serial.println("Weather refresh requested");
}

void wifiReconnectNow() {
  if (wifiApActive) return;

  WiFi.disconnect();
  WiFi.reconnect();
  screenDirty = true;
  Serial.println("WiFi reconnect requested");
}

void motionRecalibrate() {
  if (!mpuAvailable) return;

  showBootMessage("Calibrating", "Keep still...");

  if (!calibrateMPU()) {
    mpuAvailable = false;
    Serial.println("MPU recalibration failed - motion disabled");
  }

  screenDirty = true;
}

void button2HoldAction(unsigned long now) {
  switch (currentPage) {
    case EYES_PAGE: {
      Expression base = expressionChangePending ? pendingExpression : currentExpression;
      Expression next = (Expression)((base + 1) % EXPRESSION_COUNT);
      requestExpression(next);
      expressionAuto = false;
      focusSaveStats();
      lastManualExpressionChange = now;
      weatherExpressionActive = false;
      markWeatherSuggestionConsumed();
      Serial.print("B2 face -> ");
      Serial.println(expressionNames[next]);
      break;
    }

    case CLOCK_PAGE:
      clock24h = !clock24h;
      focusSaveStats();
      screenDirty = true;
      Serial.println(clock24h ? "Clock 24H" : "Clock 12H");
      break;

    case ALARM_PAGE:
      alarmToggle();
      Serial.println(currentAlarm().enabled ? "Alarm ON" : "Alarm OFF");
      break;

    case CALENDAR_PAGE:
      calShiftMonth(-1);
      Serial.print("Calendar -1 -> ");
      Serial.println(calMonthOffset);
      break;

    case STOPWATCH_PAGE:
      stopwatchLap(now);
      break;

    case TIMER_PAGE:
      timerAddMinute(now);
      break;

    case FOCUS_PAGE:
      pomoSkip(now);
      break;

    case WIFI_PAGE:
      wifiReconnectNow();
      break;

    case WEATHER_PAGE:
    case FORECAST_PAGE:
      weatherRequestNow();
      break;

    case MATRIX_PAGE:
      matrixCycleNext();
      screenDirty = true;
      break;

    case MOTION_PAGE:
      motionRecalibrate();
      break;

    case GAME_PAGE:
      gameStart(now);
      break;

    default:
      break;
  }
}

void button2SingleTap(unsigned long now) {
  registerActivity(now);

  if (currentPage == GAME_PAGE) {
    gameTogglePause(now);
    return;
  }

  ScreenPage prev = (ScreenPage)((currentPage + PAGE_COUNT - 1) % PAGE_COUNT);
  changePage(prev);
  buzzerPlay(BEEP_TAP, sizeof(BEEP_TAP) / sizeof(BEEP_TAP[0]));

  Serial.print("B2 -> ");
  Serial.println(pageNames[prev]);
}

void button2DoubleTap(unsigned long now) {
  registerActivity(now);

  if (currentPage == GAME_PAGE) {
    gameStart(now);
    return;
  }

  // On the alarm page a double-tap cycles between the three slots.
  if (currentPage == ALARM_PAGE) {
    alarmNextSlot();
    buzzerPlay(BEEP_DOUBLE, sizeof(BEEP_DOUBLE) / sizeof(BEEP_DOUBLE[0]));
    Serial.print("Alarm slot ");
    Serial.println(alarmSlot + 1);
    return;
  }

  // Bounce between the eyes and the last info page.
  changePage(currentPage == EYES_PAGE ? lastInfoPage : EYES_PAGE);
  buzzerPlay(BEEP_DOUBLE, sizeof(BEEP_DOUBLE) / sizeof(BEEP_DOUBLE[0]));
}

// Button 2 lives on pin 9, silk "UART0_RX" (GPIO20): tap = previous page,
// double-tap = eyes/last page (next alarm slot on ALARM), hold = context
// action. The fitted taller switch with its plunger glued to the stem reads
// exactly like the old one - released HIGH, pressed LOW.
void handleButton2(unsigned long now) {
  bool raw = digitalRead(BUTTON2_PIN);

  if (raw == HIGH) {
    // A real release proves the switch works: re-arm the chord even if it
    // was found stuck LOW during the first seconds after boot. That first
    // release is consumed via button2Suppress so it cannot fire a tap.
    if (button2Ignored) button2Suppress = true;
    button2EverHigh = true;
    button2Ignored = false;
  }

  // A switch that never releases for the first 3 s is either glued shut or
  // miswired. Block the B1+B2 chord (and B2 actions) until it is seen HIGH,
  // otherwise the chord would turn every one-second B1 hold into "open
  // settings". B1 keeps working on its own meanwhile.
  if (!button2EverHigh && elapsed(now, bootAt) >= 3000UL) {
    if (!button2Ignored) {
      button2Ignored = true;
      Serial.println("B2 stuck LOW - chord blocked until B2 is released");
    }
    return;
  }

  if (raw != lastButton2Raw) {
    lastButton2Raw = raw;
    button2ChangedAt = now;
  }

  if (elapsed(now, button2ChangedAt) < B2_DEBOUNCE_MS) return;

  bool pressed = false;
  bool released = false;

  if (raw != stableButton2) {
    stableButton2 = raw;
    if (!stableButton2) pressed = true;
    else released = true;
  }

  // ----- menu mode -----
  if (menuActive) {
    if (pressed) {
      button2DownAt = now;
      button2HoldHandled = false;
      button2Suppress = false;

      if (autoSleeping || displayDimmed) {
        registerActivity(now);
        button2Suppress = true;        // this press only wakes the screen
      } else {
        registerActivity(now);
      }
    }

    if (!stableButton2 && !button2HoldHandled && !button2Suppress &&
        elapsed(now, button2DownAt) >= B2_HOLD_MS) {
      button2HoldHandled = true;
      closeSettingsMenu();
      return;
    }

    if (released) {
      if (!button2HoldHandled && !button2Suppress) menuNext();
      button2HoldHandled = false;
      button2Suppress = false;
    }
    return;
  }

  // Resolve a pending single tap once the double-tap window expires.
  if (button2TapPending && elapsed(now, button2TapAt) >= B2_DOUBLE_MS) {
    button2TapPending = false;
    button2SingleTap(now);
  }

  if (pressed) {
    // A ringing alarm swallows the press: B2 stops it for good.
    if (alarmRinging) {
      alarmDismiss();
      button2DownAt = now;
      button2HoldHandled = true;
      button2Suppress = true;
      button2DoubleCandidate = false;
      button2TapPending = false;
      registerActivity(now);
      return;
    }

    button2DownAt = now;
    button2HoldHandled = false;
    button2Suppress = false;
    button2DoubleCandidate = false;

    button2WokeScreen = (autoSleeping || displayDimmed);
    registerActivity(now);

    // A press that only wakes the screen must not also trigger a tap/hold.
    if (button2WokeScreen) button2Suppress = true;

    // Second tap inside the window becomes a double-tap.
    if (button2TapPending && elapsed(now, button2TapAt) < B2_DOUBLE_MS) {
      button2TapPending = false;
      button2DoubleCandidate = true;
    }
  }

  if (released) {
    if (button2HoldHandled || button2Suppress || button2WokeScreen) {
      // Hold action or a wake-only press already consumed this one.
    } else if (button2DoubleCandidate) {
      button2DoubleCandidate = false;
      button2DoubleTap(now);
    } else {
      button2TapPending = true;
      button2TapAt = now;
    }
  }

  // B2 hold: context action for the current page.
  if (!stableButton2 && !button2HoldHandled && !button2Suppress &&
      elapsed(now, button2DownAt) >= B2_HOLD_MS) {
    button2HoldHandled = true;
    button2TapPending = false;
    button2DoubleCandidate = false;
    registerActivity(now);
    button2HoldAction(now);
  }
}

// A short press on B1 acts the moment it is released. A second press inside
// the multi-tap window then corrects the move: 2 taps = back one page from
// where the burst started, 3 taps = settings. Acting first and correcting
// later is what keeps the button feeling instant while a slow double-tap on a
// stiff switch still works. (Waiting for the window to close first made every
// page change feel 0.6 s late.)
void b1TapAction(unsigned long now) {
  uint8_t taps = (elapsed(now, b1TapAt) < B1_MULTI_TAP_MS && b1TapCount < 3)
                   ? (uint8_t)(b1TapCount + 1)
                   : 1;
  b1TapCount = taps;
  b1TapAt = now;

  if (taps == 1) b1BurstPage = currentPage;

  buzzerPlay(BEEP_TAP, sizeof(BEEP_TAP) / sizeof(BEEP_TAP[0]));

  if (menuActive) {
    // Overlay: 1 tap changes the value, 2 taps moves to the next item.
    if (taps == 1) menuActivate();
    else menuNext();
    return;
  }

  // The game owns the button while it is on screen. A burst that merely
  // passes through GAME (forward, then correcting back) must still resolve.
  if (taps == 1 && currentPage == GAME_PAGE) return;

  if (taps == 1) {
    ScreenPage next = (ScreenPage)((currentPage + 1) % PAGE_COUNT);
    changePage(next);
    Serial.print("B1 -> ");
    Serial.println(pageNames[next]);
  } else if (taps == 2) {
    // Snap back without a second wipe: forward, then instantly back one.
    ScreenPage prev = (ScreenPage)((b1BurstPage + PAGE_COUNT - 1) % PAGE_COUNT);
    changePage(prev, false);
    Serial.print("B1 double -> ");
    Serial.println(pageNames[prev]);
  } else {
    changePage(b1BurstPage, false);   // undo the two advances
    openSettingsMenu(now);
    Serial.println("B1 triple -> settings");
  }
}

void handleButton(unsigned long now) {
  bool raw = digitalRead(BUTTON_PIN);

  // A real release proves the switch is not shorted, so hold gestures are safe.
  if (raw == HIGH) buttonArmed = true;

  // If the pin never releases it is a short, not a press. Drop the boot-time
  // "held" latch after 12 s so the device can still join Wi-Fi.
  if (wifiSkipSta && !buttonArmed && elapsed(now, bootAt) >= 12000UL) {
    wifiSkipSta = false;
    wifiPhase = WIFI_PHASE_IDLE;
    wifiRetryAt = now;
    Serial.println("BUTTON1 stuck LOW - leaving setup mode");
  }

  if (raw != lastButtonRaw) {
    lastButtonRaw = raw;
    buttonChangedAt = now;
  }

  if (elapsed(now, buttonChangedAt) < DEBOUNCE_MS) return;

  bool pressed = false;
  bool released = false;

  if (raw != stableButton) {
    stableButton = raw;
    if (!stableButton) pressed = true;
    else released = true;
  }

  // ----- a ringing alarm owns the button: tap snoozes, hold stops -----
  // Do this before the page/menu logic so a press cannot navigate while the
  // alarm is going off. A one-minute timeout still dismisses it on its own.
  if (alarmRinging || alarmButtonActive) {
    if (pressed) {
      buttonDownAt = now;
      alarmButtonActive = true;
      alarmStopHandled = false;
      registerActivity(now);
      return;
    }

    if (!stableButton && alarmButtonActive && !alarmStopHandled &&
        elapsed(now, buttonDownAt) >= ALARM_STOP_HOLD_MS) {
      alarmStopHandled = true;
      longPressHandled = true;   // swallow the rest of this press
      b1TapCount = 0;
      alarmDismiss();
      return;
    }

    if (released && alarmButtonActive) {
      alarmButtonActive = false;
      if (!alarmStopHandled && alarmRinging) alarmSnooze(now);
      return;
    }

    if (alarmRinging) return;    // ignore navigation while it rings
    alarmButtonActive = false;
    alarmStopHandled = false;
  }

  // ----- chord: B1 + B2 held together opens the settings overlay -----
  if (buttonArmed && !stableButton && !stableButton2 && !button2Ignored) {
    if (chordDownAt == 0) chordDownAt = now;

    if (!menuActive && !chordHandled &&
        elapsed(now, chordDownAt) >= CHORD_HOLD_MS) {
      chordHandled = true;
      longPressHandled = true;
      wifiApHoldHandled = true;
      wifiForgetHandled = true;
      button2HoldHandled = true;
      button2Suppress = true;
      button2TapPending = false;
      button2DoubleCandidate = false;
      openSettingsMenu(now);
      return;
    }
  } else {
    chordDownAt = 0;
    if (stableButton && stableButton2) chordHandled = false;
  }

  // ----- settings overlay has its own button mapping -----
  if (menuActive) {
    if (pressed) {
      menuB1DownAt = now;
      menuB1Handled = false;

      if (autoSleeping || displayDimmed) {
        registerActivity(now);
        menuB1Handled = true;          // this press only wakes the screen
      } else {
        registerActivity(now);
      }
    }

    if (!stableButton && !menuB1Handled &&
        elapsed(now, menuB1DownAt) >= B2_HOLD_MS) {
      menuB1Handled = true;
      b1TapCount = 0;
      closeSettingsMenu();
      return;
    }

    if (released && !menuB1Handled) {
      // Act now; a second tap inside the window turns it into "next item".
      b1TapAction(now);
    }
    return;
  }

  if (pressed) {
    // Button just pressed (active LOW)
    buttonDownAt = now;
    longPressHandled = false;
    wifiApHoldHandled = false;
    wifiForgetHandled = false;
    gameExitHoldHandled = false;

    if (autoSleeping || displayDimmed) {
      wokeScreenOnPress = true;        // this press only wakes the device
      registerActivity(now);
    } else {
      wokeScreenOnPress = false;
    }

    // On the game page every press is a jump, never a page change
    if (currentPage == GAME_PAGE) {
      gameJump(now);
      wokeScreenOnPress = true;        // swallow the release
    }
  }

  if (released) {
    if (currentPage == GAME_PAGE) {
      registerActivity(now);
    } else if (!longPressHandled && !wokeScreenOnPress) {
      registerActivity(now);

      // Act on release: page change (or menu value) happens immediately.
      b1TapAction(now);
    }
  }

  // While the game is on screen the button belongs to the game.
  // A press jumps; holding GAME_EXIT_HOLD_MS leaves the game.
  if (currentPage == GAME_PAGE) {
    if (buttonArmed && !stableButton && !gameExitHoldHandled &&
        elapsed(now, buttonDownAt) >= GAME_EXIT_HOLD_MS) {
      gameExitHoldHandled = true;
      // Swallow the rest of this press, so a long hold that exits the game
      // does not then trigger the 3 s AP / 10 s forget gestures.
      longPressHandled = true;
      wifiApHoldHandled = true;
      wifiForgetHandled = true;
      gameLeave();
    }
    return;
  }

  // Long press detection (while held)
  if (buttonArmed && !stableButton && !longPressHandled &&
      elapsed(now, buttonDownAt) >= LONG_PRESS_MS) {
    longPressHandled = true;
    b1TapCount = 0;          // a held press is not part of a multi-tap
    registerActivity(now);

    // On the eyes page this hold used to just reset the face (a no-op when
    // the face was already normal). Use it to open the settings overlay,
    // since the B1+B2 chord needs the dead B2 switch.
    if (currentPage == EYES_PAGE && !pettingActive) {
      openSettingsMenu(now);
      return;
    }

    // On the alarm page the hold toggles that slot on/off, replacing the
    // B2 hold action that the dead switch used to provide.
    if (currentPage == ALARM_PAGE) {
      alarmToggle();
      Serial.println(currentAlarm().enabled ? "Alarm ON" : "Alarm OFF");
      return;
    }

    // Long press: jump back to eyes page and reset expression
    changePage(EYES_PAGE);
    requestExpression(NORMAL_EYES);

    Serial.println("Long press -> Eyes page");
  }

  // Hold 3 s: switch the AP+STA setup portal on (it is off by default)
  if (buttonArmed && !stableButton && !wifiApHoldHandled &&
      elapsed(now, buttonDownAt) >= WIFI_AP_HOLD_MS) {
    wifiApHoldHandled = true;

    if (!wifiApActive) {
      wifiStartAP();
      Serial.println("Setup portal enabled (hold 3 s)");
      screenDirty = true;
    }
  }

  // Hold 10 s: forget the saved networks and reboot into setup mode
  if (buttonArmed && !stableButton && !wifiForgetHandled &&
      elapsed(now, buttonDownAt) >= WIFI_FORGET_HOLD_MS) {
    wifiForgetHandled = true;
    Serial.println("Forgetting WiFi networks...");
    wifiClearNets();
    focusFlushNow();
    delay(150);
    ESP.restart();
  }
}

// =====================================================
// SETUP
// =====================================================

void setup() {
  Serial.begin(115200);
  delay(100);

  // USB-CDC backpressure guard. When no serial monitor is draining the port,
  // HWCDC::write() blocks for up to 20 x 100 ms per line, which froze loop()
  // for seconds and made the web UI feel sluggish. A 1 ms write timeout caps
  // the worst case at ~20 ms and still lets normal boot and event logs through.
#if defined(ARDUINO_USB_MODE) && ARDUINO_USB_MODE
  Serial.setTxTimeoutMs(1);
#endif

  Serial.println();
  Serial.println("===================================");
  Serial.println(" CUTE DESK ASSISTANT");
  Serial.println(" Phase 1: Expressions + Weather Eyes");
  Serial.println("===================================");

  // Must exist before the weather task or any weather drawing
  weatherMutex = xSemaphoreCreateMutex();

  // ----- Inputs -----
#if !TOUCH_IS_CAPACITIVE_PAD
  pinMode(TOUCH_PIN, INPUT);        // touch MODULE: plain digital input
#endif
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUTTON2_PIN, INPUT_PULLUP);
  buzzerInit();

  lastTouchRaw = stableTouch = readTouchRaw();
  lastButtonRaw = stableButton = digitalRead(BUTTON_PIN);
  lastButton2Raw = stableButton2 = digitalRead(BUTTON2_PIN);
  button2EverHigh = (stableButton2 == HIGH);
  touchChangedAt = millis();
  buttonChangedAt = millis();
  button2ChangedAt = millis();
  buttonDownAt = millis();
  bootAt = millis();

  // ----- I2C + display -----
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(I2C_CLOCK_HZ);

  // Last argument false = don't call Wire.begin() again (it would
  // re-initialise the bus on the default pins and ignore SDA_PIN/SCL_PIN)
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false)) {
    // Keep running headless: buzzer, alarm, buttons and the web UI are
    // still useful, and displayFlush() is gated off by oledPresent.
    oledPresent = false;
    Serial.println("SSD1306 initialization FAILED - continuing without display");
  }

  // Never let an over-wide string wrap onto the next row. Every screen is
  // laid out by absolute coordinates, so wrapping just overlaps other text.
  // Text that is too wide now clips at the edges instead of spilling down.
  display.setTextWrap(false);

  display.clearDisplay();
  displayFlush();

  randomSeed(esp_random());

  matrixInit();   // load saved pictures, text settings and brightness
  focusLoadStats();   // pomodoro count for today + game best score

  // A reset keeps the RTC epoch but not the POSIX TZ environment. Apply the
  // saved zone right now so the retained time renders correctly (IST, not
  // UTC) even before Wi-Fi connects and configTzTime() starts SNTP.
  setenv("TZ", TZ_TABLE[tzIndex].posix, 1);
  tzset();
  Serial.print("Boot TZ: ");
  Serial.println(TZ_TABLE[tzIndex].label);

  time_t bootTime = time(nullptr);
  if (bootTime > 1700000000L) {
    struct tm btm;
    localtime_r(&bootTime, &btm);
    Serial.printf("Boot clock: %02d:%02d\n", btm.tm_hour, btm.tm_min);
  } else {
    Serial.println("Boot clock: waiting for NTP");
  }

  showBootMessage("CUTE DESK", "ASSISTANT");
  delay(1000);

  // ----- Motion sensor -----
  showBootMessage("Initializing", "Motion Sensor...");
  mpuAvailable = initMPU6050();

  if (mpuAvailable) {
    showBootMessage("Calibrating", "Keep still...");

    if (!calibrateMPU()) {
      mpuAvailable = false;   // don't run motion with an unknown baseline
      Serial.println("MPU calibration failed - motion disabled");
    }
  } else {
    showBootMessage("No IMU found", "Continuing...");
    delay(800);
  }

  // ----- Weather task -----
  // 12 KB stack: TLS + JSON parsing need more than 8 KB
  xTaskCreatePinnedToCore(
    weatherTask,         // function
    "weather",           // name
    12288,               // stack size (bytes)
    nullptr,             // parameter
    1,                   // priority
    &weatherTaskHandle,
    0                    // core 0 (loop runs on core 1)
  );

  // ----- WiFi -----
  startWiFi();

  // ----- Timing seeds -----
  unsigned long now = millis();
  lastActivity = now;
  lastAnimMicros = micros();
  scheduleNextBlink(now);
  nextIdleLook = now + random(2000, 4000);

  // "Pretend the last manual change was a full lockout ago" so the weather
  // expression is allowed right away (0 would block it for the first 60 s).
  lastManualExpressionChange = now - WEATHER_EXPRESSION_LOCKOUT_MS;

  // ----- Ready! -----
  showBootMessage("Ready!", ":)");
  delay(500);

  currentPage = EYES_PAGE;
  eyesDirty = true;
  screenDirty = true;

  Serial.println("Setup complete!");
  Serial.print("Free heap: ");
  Serial.print(ESP.getFreeHeap());
  Serial.println(" bytes");

  // No boot chime: the buzzer stays silent until something actually
  // happens. Use 'b' in the Serial Monitor for a volume test.
  Serial.println("Buzzer: GPIO3  (b = test, i = invert polarity, m = mute, s = silence)");
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {
  unsigned long loopStartUs = micros();
  unsigned long now = millis();

  // ----- Inputs -----
  handleTouch(now);
  handleButton(now);
  handleButton2(now);
  handleBuzzerSerial();

  // ----- Sensors & connectivity -----
  updateMotion(now);
  manageWiFi(now);
  serviceWeather(now);
  updateTimer(now);  // countdown alarm + auto page switch
  updateAlarm(now);  // wall-clock alarm (ignores mute + quiet hours)
  updateBuzzer(now); // non-blocking beep sequencing
  updateFocus(now);  // pomodoro work/break phases
  updateGame(now);   // mini game physics (only on the GAME page)
  matrixLoop(now);   // web server + canvas text/animations

  // ----- Weather-reactive expressions -----
  updateWeatherExpression(now);
  updateAutoExpression(now);

  // ----- Deferred flash write (2 s after the last change) -----
  if (prefsDirty && elapsed(now, prefsDirtyAt) >= 2000UL) {
    focusFlushNow();
  }

  // ----- Power saving -----
  updatePowerSaving(now);

  // ----- Display -----
  // With contrast at 0 the panel is invisible, so skip drawing entirely;
  // registerActivity() clears displayBlanked and forces one fresh frame.
  if (displayBlanked) {
    // nothing to show until the next button/touch wakes the screen
  } else if (menuActive) {
    if (menuDirty || elapsed(now, lastScreenRefresh) >= 250UL) {
      drawSettingsMenu();
    }
  } else if (currentPage == EYES_PAGE) {
    updateEyes(now);
  } else {
    updateInfoPage(now);
  }

  delay(1);   // yield to the RTOS; the OLED transfer is the real time sink

  // ----- Loop timing (SYSTEM page + Serial once a second) -----
  unsigned long dtUs = micros() - loopStartUs;
  loopAvgUs = (loopAvgUs * 15UL + dtUs) / 16UL;
  if (dtUs > loopMaxUs) loopMaxUs = dtUs;

  static unsigned long statsAt = 0;
  if (elapsed(now, statsAt) >= 1000UL) {
    statsAt = now;
    if (Serial.availableForWrite() >= 96) {   // never stall the loop on a full CDC buffer
      Serial.printf("loop avg %lu us, max %lu us | render %lu us, flush %lu us\n",
                    loopAvgUs, loopMaxUs, renderTimeUs, flushTimeUs);
    }
    loopMaxUs = 0;
  }
}
