"""
Pinout card for the ESP32-C3 SuperMini as used by this build.

Draws the board with the silkscreen names that are ACTUALLY printed on the
board (bare numbers for GPIO0-10, TX/RX for GPIO21/20) and, next to each pad,
the GPIO number and what it connects to.

Run:  python c3_pinout.py   ->  c3_pinout.png
"""
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch, Circle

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

# (silk text, gpio number, function, colour)   bottom (USB) -> top (antenna)
LEFT = [
    ("0",   "0",   "-",             GREY),
    ("1",   "1",   "-",             GREY),
    ("2",   "2",   "strapping - leave", RED),
    ("3",   "3",   "BUZZER I/O",    ORG),
    ("4",   "4",   "SDA  OLED+MPU", BLU),
    ("3V3", "3V3", "3.3 V rail",    RED),
    ("GND", "GND", "ground rail",   BLK),
    ("5V",  "5V",  "VBUS - unused", GREY),
]
RIGHT = [
    ("TX", "21", "B1  forward",   WHT),
    ("RX", "20", "B2  back",      WHT),
    ("10", "10", "TOUCH OUT",     GRN),
    ("9",  "9",  "BOOT - leave",  GREY),
    ("8",  "8",  "LED - leave",   GREY),
    ("7",  "7",  "-",             GREY),
    ("6",  "6",  "-",             GREY),
    ("5",  "5",  "SCL  OLED+MPU", YEL),
]


def main():
    fig = plt.figure(figsize=(12.2, 10.2), dpi=160)
    gs = fig.add_gridspec(1, 2, width_ratios=[1.0, 1.12], wspace=0.04)
    ax = fig.add_subplot(gs[0, 0])
    tx = fig.add_subplot(gs[0, 1])
    tx.axis("off")

    ax.set_xlim(0, 10)
    ax.set_ylim(0, 13)
    ax.set_aspect("equal")
    ax.axis("off")

    bx0, bx1, by0, by1 = 4.35, 7.35, 1.55, 11.55
    cx = (bx0 + bx1) / 2
    ax.add_patch(FancyBboxPatch((bx0, by0), bx1 - bx0, by1 - by0,
                                boxstyle="round,pad=0,rounding_size=0.25",
                                facecolor=BOARD, edgecolor=EDGE, lw=2,
                                zorder=2))

    # antenna meander
    xs = np.linspace(bx0 + 0.55, bx1 - 0.55, 9)
    ys = [10.95 + (0.33 if i % 2 else 0.0) for i in range(len(xs))]
    ax.plot(xs, ys, color=PAD, lw=2.2, solid_capstyle="round", zorder=4)
    ax.text(cx, 10.45, "antenna", color="#7c8a83", fontsize=7.2,
            ha="center", zorder=5)

    # USB-C
    ax.add_patch(FancyBboxPatch((cx - 0.42, 1.08), 0.84, 0.52,
                                boxstyle="round,pad=0,rounding_size=0.15",
                                facecolor="#8d9691", edgecolor="#5a625e", lw=1,
                                zorder=3))
    ax.text(cx, 0.62, "USB-C", color=GREY, fontsize=8.2, ha="center",
            fontweight="bold")

    # chips
    ax.add_patch(Rectangle((cx - 0.65, 6.55), 1.3, 1.45, facecolor="#25403a",
                           edgecolor=EDGE, lw=1, zorder=3))
    ax.text(cx, 7.27, "C3", color="#86b3a4", fontsize=7, ha="center",
            va="center", zorder=4)
    ax.add_patch(Rectangle((cx - 0.65, 8.55), 1.3, 1.35, facecolor="#31473f",
                           edgecolor=EDGE, lw=1, zorder=3))
    ax.text(cx, 9.22, "RF", color="#a3bcb2", fontsize=7, ha="center",
            va="center", zorder=4)

    # BOOT / RST
    for px in (cx - 0.62, cx + 0.62):
        ax.add_patch(Circle((px, 2.42), 0.15, facecolor=PAD,
                            edgecolor="#6b5410", lw=1, zorder=4))

    # ---- pads ----------------------------------------------------------
    y0, step = 2.05, 1.12
    for i, (silk, gpio, func, col) in enumerate(LEFT):
        y = y0 + i * step
        ax.add_patch(Rectangle((bx0 - 0.34, y - 0.11), 0.34, 0.22,
                               facecolor=PAD, edgecolor="#6b5410", lw=0.7,
                               zorder=5))
        bold = silk in ("TX", "RX")
        ax.text(bx0 - 0.55, y, silk, color=(RED if bold else INK),
                fontsize=(12.5 if bold else 11), ha="right", va="center",
                fontweight="bold", zorder=6)
        ax.text(bx0 - 0.55, y - 0.34, gpio if gpio in ("3V3", "GND", "5V")
                else "GPIO " + gpio, color=GREY, fontsize=6.6, ha="right",
                va="top", zorder=6)
        if col is not GREY:
            ax.add_patch(Circle((bx0 - 0.17, y), 0.065, facecolor=col,
                                edgecolor="white", lw=0.4, zorder=7))

    for i, (silk, gpio, func, col) in enumerate(RIGHT):
        y = y0 + i * step
        ax.add_patch(Rectangle((bx1, y - 0.11), 0.34, 0.22, facecolor=PAD,
                               edgecolor="#6b5410", lw=0.7, zorder=5))
        bold = silk in ("TX", "RX")
        ax.text(bx1 + 0.55, y, silk, color=(RED if bold else INK),
                fontsize=(12.5 if bold else 11), ha="left", va="center",
                fontweight="bold", zorder=6)
        ax.text(bx1 + 0.55, y - 0.34, "GPIO " + gpio, color=GREY, fontsize=6.6,
                ha="left", va="top", zorder=6)
        if col is not GREY:
            ax.add_patch(Circle((bx1 + 0.17, y), 0.065, facecolor=col,
                                edgecolor="white", lw=0.4, zorder=7))

    # ---- in-board note -------------------------------------------------
    ax.text(cx, 4.55, "TX = GPIO21\nRX = GPIO20",
            color="#ffb0b0", fontsize=8.2, ha="center", va="center",
            zorder=6, linespacing=1.7)

    # ---- orientation ---------------------------------------------------
    ax.annotate("", xy=(1.85, 10.4), xytext=(1.85, 1.9),
                arrowprops=dict(arrowstyle="-|>", color=GREY, lw=1.4))
    ax.text(1.58, 6.15, "away from USB   (antenna end)", rotation=90,
            color=GREY, fontsize=8.2, ha="center", va="center")

    ax.set_title("Hold the board component-side up, USB-C at the bottom",
                 fontsize=10.5, pad=8)

    # ---- table ---------------------------------------------------------
    tx.set_xlim(0, 1)
    tx.set_ylim(0, 1)
    tx.text(0.0, 0.99, "Silk name   ->   GPIO   ->   connects to", fontsize=11.5,
            fontweight="bold", va="top")

    rows = [("left",) + r for r in LEFT] + [("right",) + r for r in RIGHT]

    y = 0.925
    tx.text(0.0, y, "LEFT ROW", fontsize=8, color=GREY, fontweight="bold")
    y -= 0.035
    for side, silk, gpio, func, col in rows:
        if side == "right" and silk == "TX":
            y -= 0.012
            tx.text(0.0, y, "RIGHT ROW", fontsize=8, color=GREY,
                    fontweight="bold")
            y -= 0.035
        bold = silk in ("TX", "RX")
        tx.text(0.02, y, silk, fontsize=(10.5 if bold else 9.8),
                color=(RED if bold else INK), fontweight="bold", va="center")
        tx.text(0.215, y, gpio if gpio in ("3V3", "GND", "5V") else "GPIO " + gpio,
                fontsize=8.6, color="#555555", va="center")
        tx.add_patch(Circle((0.395, y), 0.011, facecolor=col,
                            edgecolor="#888888", lw=0.5,
                            transform=tx.transAxes, clip_on=False))
        tx.text(0.425, y, func, fontsize=9.2,
                color=(INK if col is GREY else col), va="center",
                fontweight=("bold" if col is not GREY else "normal"))
        y -= 0.0475

    notes = [
        "",
        "Button switches: one leg to the pad, the other leg to GND.  Solder the",
        "diagonally opposite legs - the two legs along one long side are shorted",
        "internally and would read as permanently pressed.",
        "",
        "TX / RX are free in this build because USB CDC is enabled, so the console",
        "does not use them.  That is exactly why CDC On Boot must be Enabled.",
        "",
        "Do not use: GPIO2 (strapping), GPIO8 (strapping + onboard LED), GPIO9",
        "(BOOT button), 5V.  GPIO18/19 are the USB pair and are not on the header.",
    ]
    yy = 0.085
    for line in notes:
        tx.text(0.0, yy, line, fontsize=8.3, color="#333333", va="top")
        yy -= 0.0295

    fig.suptitle("ESP32-C3 SuperMini - the names printed on the board, and "
                 "where every part goes", fontsize=12.8, y=0.995)
    fig.savefig("c3_pinout.png", bbox_inches="tight", facecolor="white")
    print("wrote c3_pinout.png")


if __name__ == "__main__":
    main()
