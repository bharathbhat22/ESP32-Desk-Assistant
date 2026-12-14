"""
Wiring card for the ESP32-C3 SuperMini desk assistant.

Every pin below is taken from the firmware defines (sketch_nov26a.ino):
    SDA_PIN 4   SCL_PIN 5   TOUCH_PIN 10   BUTTON_PIN 21
    BUTTON2_PIN 20   BUZZER_PIN 3   OLED_ADDR 0x3C   MPU_ADDR 0x68

The board names are the ones actually printed on the module:
left row  0 1 2 3 4 3V3 GND 5V
right row TX RX 10 9 8 7 6 5

Run:  python wiring_guide.py   ->  wiring_guide.png
"""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch, Circle, FancyArrowPatch

BOARD = "#16302a"
EDGE = "#0b1714"
PAD = "#c9a227"
GREY = "#8a938e"
INK = "#111111"

RED = "#d63b3b"
BLK = "#2b2b2b"
BLU = "#2f6fd0"
YEL = "#bf9b00"
GRN = "#2e9e4f"
WHT = "#5d6660"
ORG = "#d9741a"

LEFT = [
    ("0",   "0",   GREY),
    ("1",   "1",   GREY),
    ("2",   "2",   RED),
    ("3",   "3",   ORG),
    ("4",   "4",   BLU),
    ("3V3", "3V3", RED),
    ("GND", "GND", BLK),
    ("5V",  "5V",  GREY),
]
RIGHT = [
    ("TX", "21", WHT),
    ("RX", "20", WHT),
    ("10", "10", GRN),
    ("9",  "9",  GREY),
    ("8",  "8",  GREY),
    ("7",  "7",  GREY),
    ("6",  "6",  GREY),
    ("5",  "5",  YEL),
]

CARDS_A = [
    ("OLED   SSD1306 128x64   addr 0x3C", [
        ("GND", "GND", BLK), ("VCC", "3V3", RED),
        ("SCL", "5", YEL), ("SDA", "4", BLU)]),
    ("MPU6050   GY-521   addr 0x68", [
        ("VCC", "3V3", RED), ("GND", "GND", BLK),
        ("SCL", "5", YEL), ("SDA", "4", BLU),
        ("AD0", "GND", BLK)]),
    ("TTP223   touch", [
        ("VCC", "3V3", RED), ("GND", "GND", BLK), ("I/O", "10", GRN)]),
]

CARDS_B = [
    ("B1  forward (right side)", [
        ("leg A", "TX", WHT), ("leg B", "GND", BLK)]),
    ("B2  back (left side)", [
        ("leg A", "RX", WHT), ("leg B", "GND", BLK)]),
    ("Buzzer module", [
        ("VCC", "3V3", RED), ("GND", "GND", BLK), ("I/O", "3", ORG)]),
]

RULES = [
    "Every GND joins one bus that reaches the board's GND pad.",
    "Every VCC goes to 3V3 - never to 5V.",
    "OLED pin order varies by batch: read the module's own silk.",
    "MPU6050 AD0 must go to GND, otherwise it answers at 0x69.",
    "TTP223: leave the A and B mode pads unsoldered (momentary).",
    "Switch: solder diagonally opposite legs, never the same side.",
    "Buzzer module is active LOW: 3V3 VCC is what makes that safe.",
]


def draw_board(ax):
    ax.set_xlim(0, 5)
    ax.set_ylim(0, 11.4)
    ax.set_aspect("equal")
    ax.axis("off")

    bx0, bx1, by0, by1 = 1.75, 3.55, 0.75, 10.15
    cx = (bx0 + bx1) / 2
    ax.add_patch(FancyBboxPatch((bx0, by0), bx1 - bx0, by1 - by0,
                                boxstyle="round,pad=0,rounding_size=0.22",
                                facecolor=BOARD, edgecolor=EDGE, lw=1.8, zorder=2))

    ax.add_patch(FancyBboxPatch((cx - 0.34, 0.42), 0.68, 0.36,
                                boxstyle="round,pad=0,rounding_size=0.1",
                                facecolor="#8d9691", edgecolor="#5a625e", lw=0.9,
                                zorder=3))
    ax.text(cx, 0.16, "USB-C", color=GREY, fontsize=7.5, ha="center",
            fontweight="bold")

    ax.text(cx, 9.75, "antenna", color="#7c8a83", fontsize=6.8, ha="center")

    y0, step = 1.25, 1.13
    for i, (silk, gpio, col) in enumerate(LEFT):
        y = y0 + i * step
        ax.add_patch(Rectangle((bx0 - 0.26, y - 0.09), 0.26, 0.18,
                               facecolor=PAD, edgecolor="#6b5410", lw=0.6, zorder=5))
        ax.text(bx0 - 0.42, y, silk, color=INK, fontsize=10.5, ha="right",
                va="center", fontweight="bold", zorder=6)
        ax.text(bx0 - 0.42, y - 0.3, gpio if gpio in ("3V3", "GND", "5V")
                else "GPIO " + gpio, color=GREY, fontsize=6.2, ha="right",
                va="top", zorder=6)
        if col is not GREY:
            ax.add_patch(Circle((bx0 - 0.13, y), 0.06, facecolor=col,
                                edgecolor="white", lw=0.4, zorder=7))

    for i, (silk, gpio, col) in enumerate(RIGHT):
        y = y0 + i * step
        ax.add_patch(Rectangle((bx1, y - 0.09), 0.26, 0.18, facecolor=PAD,
                               edgecolor="#6b5410", lw=0.6, zorder=5))
        bold = silk in ("TX", "RX")
        ax.text(bx1 + 0.42, y, silk, color=(RED if bold else INK),
                fontsize=(12 if bold else 10.5), ha="left", va="center",
                fontweight="bold", zorder=6)
        ax.text(bx1 + 0.42, y - 0.3, "GPIO " + gpio, color=GREY, fontsize=6.2,
                ha="left", va="top", zorder=6)
        if col is not GREY:
            ax.add_patch(Circle((bx1 + 0.13, y), 0.06, facecolor=col,
                                edgecolor="white", lw=0.4, zorder=7))

    ax.text(cx, 4.9, "TX = GPIO21\nRX = GPIO20",
            color="#ffb0b0", fontsize=8.0, ha="center", va="center",
            linespacing=1.6, zorder=6)

    ax.annotate("", xy=(0.62, 9.6), xytext=(0.62, 1.3),
                arrowprops=dict(arrowstyle="-|>", color=GREY, lw=1.2))
    ax.text(0.42, 5.4, "away from USB", rotation=90, color=GREY, fontsize=7.4,
            ha="center", va="center")

    ax.set_title("The names printed on the board", fontsize=10.5, pad=6)


def draw_card(ax, x, y_top, w, title, rows):
    h = 0.050 + len(rows) * 0.042 + 0.016
    ax.add_patch(FancyBboxPatch((x, y_top - h), w, h,
                                boxstyle="round,pad=0,rounding_size=0.012",
                                facecolor="#f4f6f7", edgecolor="#c3ccd2",
                                lw=0.9, transform=ax.transAxes, clip_on=False))
    ax.text(x + 0.014, y_top - 0.028, title, fontsize=8.4, fontweight="bold",
            color=INK, va="center", transform=ax.transAxes)
    yy = y_top - 0.050 - 0.014
    for (pin, pad, col) in rows:
        ax.text(x + 0.020, yy, pin, fontsize=8.0, color="#444444", va="center",
                transform=ax.transAxes)
        ax.add_patch(Circle((x + 0.150, yy), 0.0075, facecolor=col,
                            edgecolor="#8a8a8a", lw=0.4,
                            transform=ax.transAxes, clip_on=False))
        ax.text(x + 0.170, yy, "->  " + pad, fontsize=8.6, color=INK,
                fontweight="bold", va="center", transform=ax.transAxes)
        yy -= 0.042
    return y_top - h


def draw_cards(ax):
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis("off")

    w = 0.475
    y = 0.995
    for (title, rows) in CARDS_A:
        y = draw_card(ax, 0.012, y, w, title, rows) - 0.028

    y = 0.995
    for (title, rows) in CARDS_B:
        y = draw_card(ax, 0.512, y, w, title, rows) - 0.028

    ax.add_patch(FancyBboxPatch((0.512, 0.02), w, y - 0.05,
                                boxstyle="round,pad=0,rounding_size=0.012",
                                facecolor="#fff8f2", edgecolor="#e6c9a8",
                                lw=0.9, transform=ax.transAxes, clip_on=False))
    ax.text(0.526, y - 0.030, "Rules", fontsize=8.6, fontweight="bold",
            color="#8a4b10", va="top", transform=ax.transAxes)
    yy = y - 0.072
    for r in RULES:
        ax.text(0.526, yy, "- " + r, fontsize=7.1, color="#5a3a14", va="top",
                transform=ax.transAxes, wrap=True)
        yy -= 0.043


def main():
    fig = plt.figure(figsize=(13.4, 9.4), dpi=165)
    gs = fig.add_gridspec(1, 2, width_ratios=[0.92, 1.35], wspace=0.06)
    ax = fig.add_subplot(gs[0, 0])
    ax2 = fig.add_subplot(gs[0, 1])
    draw_board(ax)
    draw_cards(ax2)
    fig.suptitle("Wiring card - ESP32-C3 SuperMini desk assistant   "
                 "(arrow means: solder this module pin to that board pad)",
                 fontsize=12.0, y=0.985)
    fig.savefig("wiring_guide.png", bbox_inches="tight", facecolor="white")
    print("wrote wiring_guide.png")


if __name__ == "__main__":
    main()
