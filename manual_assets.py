"""Regenerate the manual's board and wiring diagrams from the CORE pinout.

The board is the ESP32-C3 CORE "contracted version" (21 x 51 mm, micro-USB,
2 x 16 castellated pads).  Pin numbers and silk names follow the vendor
pinout: 1-16 down the left row, 17-32 down the right row, with the antenna
at the top and micro-USB at the bottom.

Run:  python manual_assets.py
  -> manual/assets/pinout.png, wiring.png, case_plan.png, button_assembly.png
"""
import os
import shutil

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Rectangle, Circle

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.join(HERE, "manual", "assets")
CASE_OUT = r"C:\Users\bhatb\Downloads\ESP32_Desk_Case_C3\out"

PCB = "#0d3c4d"
PCB_EDGE = "#082c39"
GOLD = "#d9a63a"
GOLD_EDGE = "#8a6420"
POWER = "#8e44ad"
GND = "#4d4d4d"
SDA = "#2f6fd0"
SCL = "#e0a800"
TOUCH = "#2e9e57"
BUZZ = "#d35400"
BTN = "#5b6b7f"
LEAVE = "#b9c3cc"
NC = "#cfd6dc"

# (pin, colour, name, connection)
LEFT = [
    (1, GND, "GND", "ground rail"),
    (2, LEAVE, "GPIO0", "ADC only - leave"),
    (3, LEAVE, "GPIO1", "UART1 - leave"),
    (4, LEAVE, "GPIO12", "onboard LED - leave"),
    (5, LEAVE, "GPIO18", "USB D- - leave"),
    (6, LEAVE, "GPIO19", "USB D+ - leave"),
    (7, GND, "GND", "ground rail"),
    (8, BTN, "GPIO21", "B1 forward"),
    (9, BTN, "GPIO20", "B2 back"),
    (10, LEAVE, "GPIO13", "onboard LED - leave"),
    (11, NC, "NC", "not connected"),
    (12, NC, "RST", "reset - leave"),
    (13, POWER, "3.3V", "3.3 V rail"),
    (14, GND, "GND", "ground rail"),
    (15, NC, "PWB", "unused - leave"),
    (16, POWER, "5V", "VBUS - unused"),
]
RIGHT = [
    (17, GND, "GND", "ground rail"),
    (18, POWER, "3.3V", "3.3 V rail"),
    (19, LEAVE, "GPIO2", "strapping - leave"),
    (20, BUZZ, "GPIO3", "BUZZER I/O"),
    (21, TOUCH, "GPIO10", "TOUCH OUT"),
    (22, LEAVE, "GPIO6", "free"),
    (23, LEAVE, "GPIO7", "free"),
    (24, LEAVE, "GPIO11", "free"),
    (25, GND, "GND", "ground rail"),
    (26, POWER, "3.3V", "3.3 V rail"),
    (27, SCL, "GPIO5", "SCL  OLED+MPU"),
    (28, SDA, "GPIO4", "SDA  OLED+MPU"),
    (29, LEAVE, "GPIO8", "strapping - leave"),
    (30, LEAVE, "GPIO9", "BOOT - leave"),
    (31, POWER, "5V", "VBUS - unused"),
    (32, GND, "GND", "ground rail"),
]
USED = {r[0]: r[1] for r in LEFT + RIGHT}


def board(ax, numbers=True):
    """Draw the 21 x 51 board, pads 1..16 (left) and 17..32 (right)."""
    ax.set_xlim(-4.5, 25.5)
    ax.set_ylim(-6.8, 54.0)
    ax.set_aspect("equal")
    ax.axis("off")

    ax.add_patch(FancyBboxPatch((0, 0), 21, 51,
                                boxstyle="round,pad=0,rounding_size=1.6",
                                fc=PCB, ec=PCB_EDGE, lw=1.2, zorder=1))
    # micro-USB shell
    ax.add_patch(Rectangle((6.1, -2.0), 8.8, 2.2, fc="#b9bec3",
                           ec="#6d747a", lw=0.8, zorder=2))
    ax.add_patch(Rectangle((8.3, -0.4), 4.4, 1.1, fc="#7d858c",
                           ec="none", zorder=3))
    # antenna zig-zag
    xs, ys = [], []
    for i in range(7):
        xs += [3.0 + i * 2.2, 4.1 + i * 2.2]
        ys += [49.2, 50.4] if i % 2 == 0 else [50.4, 49.2]
    ax.plot(xs, ys, color="#e0b64a", lw=1.4, zorder=4)
    ax.text(10.5, 51.6, "antenna", ha="center", va="bottom", fontsize=5.5,
            color="#333")
    # main parts
    ax.add_patch(Rectangle((3.2, 37.0), 8.4, 8.0, fc="#174c5e",
                           ec="#3c7183", lw=0.7, zorder=4))
    ax.text(7.4, 41.0, "RF", ha="center", va="center", fontsize=5,
            color="#9fc7d4")
    ax.add_patch(Rectangle((5.2, 25.0), 10.6, 9.0, fc="#111c22",
                           ec="#3c7183", lw=0.7, zorder=4))
    ax.text(10.5, 29.5, "ESP32-C3", ha="center", va="center", fontsize=4.4,
            color="#b9d4de")
    ax.add_patch(Rectangle((5.2, 16.0), 10.6, 6.6, fc="#111c22",
                           ec="#3c7183", lw=0.7, zorder=4))
    ax.text(10.5, 19.3, "4 MB flash", ha="center", va="center", fontsize=4.2,
            color="#b9d4de")
    for (bx, lbl) in ((8.0, "RST"), (13.0, "BOOT")):
        ax.add_patch(Circle((bx, 8.4), 1.5, fc="#d7dde1", ec="#8d979e",
                            lw=0.6, zorder=4))
        ax.text(bx, 5.7, lbl, ha="center", va="top", fontsize=4.2,
                color="#d6e4ea")

    # 16 pads per long edge
    for i in range(16):
        y = 43.1 - i * 2.54
        col_l = USED.get(i + 1, GOLD)
        col_r = USED.get(i + 17, GOLD)
        ax.add_patch(Rectangle((-0.2, y - 0.7), 1.9, 1.4, fc=col_l,
                               ec=GOLD_EDGE, lw=0.35, zorder=5))
        ax.add_patch(Rectangle((19.3, y - 0.7), 1.9, 1.4, fc=col_r,
                               ec=GOLD_EDGE, lw=0.35, zorder=5))
        if numbers:
            ax.text(-1.0, y, str(i + 1), ha="right", va="center",
                    fontsize=4.8, color="#333")
            ax.text(22.0, y, str(i + 17), ha="left", va="center",
                    fontsize=4.8, color="#333")

    ax.text(10.5, -3.6, "micro-USB", ha="center", va="top", fontsize=5.5,
            color="#333")
    ax.text(10.5, -5.0, "21 x 51 mm", ha="center", va="top", fontsize=5.5,
            color="#333")


def table(ax, rows, heading):
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis("off")
    ax.text(0.0, 0.99, heading, fontsize=8.5, fontweight="bold",
            color="#333", va="top")
    n = len(rows)
    y0, step = 0.925, 0.052
    for i, (pin, col, name, conn) in enumerate(rows):
        y = y0 - i * step
        ax.text(0.02, y, str(pin), fontsize=7.4, va="center", ha="right",
                color="#555")
        ax.add_patch(Rectangle((0.07, y - 0.018), 0.035, 0.036, fc=col,
                               ec="#ffffff", lw=0.3))
        ax.text(0.13, y, name, fontsize=7.4, va="center", color="#222",
                fontweight="bold" if col not in (LEAVE, NC) else "normal")
        ax.text(0.40, y, conn, fontsize=6.8, va="center",
                color="#444" if col not in (LEAVE, NC) else "#888")


def pinout():
    fig = plt.figure(figsize=(11, 13), dpi=150)
    fig.suptitle("ESP32-C3 CORE (21 x 51 mm) - header pins used by this build",
                 fontsize=17, y=0.975)
    fig.text(0.5, 0.945,
             "Hold the board component-side up with the micro-USB at the "
             "bottom.  In the case it lies flat with the micro-USB at the right.",
             ha="center", fontsize=9, color="#555")

    bax = fig.add_axes([0.10, 0.13, 0.28, 0.66])
    board(bax)

    table(fig.add_axes([0.48, 0.09, 0.24, 0.83]), LEFT,
          "LEFT ROW  (pins 1-16)")
    table(fig.add_axes([0.74, 0.09, 0.24, 0.83]), RIGHT,
          "RIGHT ROW  (pins 17-32)")

    fig.text(0.5, 0.035,
             "B1/B2 use the UART0 pins (8, 9); USB CDC On Boot frees them. "
             "Do not use GPIO2/8/9 (strapping) or GPIO18/19 (USB).",
             ha="center", fontsize=8.8, color="#444")
    path = os.path.join(ASSETS, "pinout.png")
    fig.savefig(path, facecolor="white")
    plt.close(fig)
    print("wrote", path)


def card(fig, rect, title, rows, color="#5a6a7a"):
    ax = fig.add_axes(rect)
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis("off")
    ax.add_patch(FancyBboxPatch((0.01, 0.02), 0.98, 0.96,
                                boxstyle="round,pad=0,rounding_size=0.03",
                                fc="#f7f9fb", ec="#c8d2da", lw=1.0))
    ax.text(0.05, 0.90, title, fontsize=10.5, fontweight="bold", va="top",
            color="#233")
    n = len(rows)
    y0 = 0.73 if n <= 4 else 0.70
    step = min(0.17, 0.58 / max(n, 1))
    for i, (name, val, col) in enumerate(rows):
        y = y0 - i * step
        ax.text(0.08, y, name, fontsize=8.6, va="center", color="#333")
        ax.add_patch(Circle((0.40, y), 0.028, fc=col, ec="none"))
        ax.text(0.47, y, "->", fontsize=8, va="center", color="#777")
        ax.text(0.55, y, val, fontsize=8.6, va="center", color="#111",
                fontweight="bold")


def wiring():
    fig = plt.figure(figsize=(16, 12), dpi=140)
    fig.suptitle("Wiring card - ESP32-C3 CORE desk assistant", fontsize=18,
                 y=0.975)
    fig.text(0.5, 0.945,
             "Solder each module pin to the board header pin shown.  The "
             "board is drawn with the micro-USB at the bottom.",
             ha="center", fontsize=9.5, color="#555")

    bax = fig.add_axes([0.03, 0.17, 0.19, 0.58])
    board(bax, numbers=True)

    card(fig, [0.27, 0.60, 0.34, 0.31], "OLED  SSD1306 128x64   addr 0x3C", [
        ("GND", "GND  (any)", GND),
        ("VCC", "3.3V  (13/18/26)", POWER),
        ("SCL", "GPIO5  (pin 27)", SCL),
        ("SDA", "GPIO4  (pin 28)", SDA),
    ])
    card(fig, [0.64, 0.73, 0.34, 0.18], "B1 forward  (right button)", [
        ("leg A", "GPIO21  (pin 8)", BTN),
        ("leg B", "GND", GND),
    ])
    card(fig, [0.64, 0.52, 0.34, 0.18], "B2 back  (left button)", [
        ("leg A", "GPIO20  (pin 9)", BTN),
        ("leg B", "GND", GND),
    ])
    card(fig, [0.27, 0.28, 0.34, 0.28], "MPU6050  GY-521   addr 0x68", [
        ("VCC", "3.3V  (13/18/26)", POWER),
        ("GND", "GND  (any)", GND),
        ("SCL", "GPIO5  (pin 27)", SCL),
        ("SDA", "GPIO4  (pin 28)", SDA),
        ("AD0", "GND", GND),
    ])
    card(fig, [0.27, 0.06, 0.34, 0.18], "TTP223  touch", [
        ("VCC", "3.3V", POWER),
        ("GND", "GND", GND),
        ("I/O", "GPIO10  (pin 21)", TOUCH),
    ])
    card(fig, [0.64, 0.26, 0.34, 0.20], "Active buzzer module (8550)", [
        ("VCC", "3.3V", POWER),
        ("GND", "GND", GND),
        ("I/O", "GPIO3  (pin 20)", BUZZ),
    ])

    ax = fig.add_axes([0.64, 0.055, 0.34, 0.18])
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis("off")
    ax.add_patch(FancyBboxPatch((0.01, 0.02), 0.98, 0.96,
                                boxstyle="round,pad=0,rounding_size=0.03",
                                fc="#fdf6ec", ec="#e2c08f", lw=1.0))
    ax.text(0.05, 0.94, "Rules", fontsize=10.5, fontweight="bold", va="top",
            color="#7a4a10")
    rules = [
        "Every VCC is 3.3 V - never 5 V.",
        "All grounds are one bus (pins 1,7,14,17,25,32).",
        "MPU AD0 must go to GND, or it answers at 0x69.",
        "TTP223: leave A and B pads unsoldered (momentary).",
        "Switch: use diagonally opposite legs.",
        "Buzzer module is active LOW.",
    ]
    for i, s in enumerate(rules):
        ax.text(0.06, 0.78 - i * 0.135, "- " + s, fontsize=7.6,
                va="center", color="#5a3a10")

    path = os.path.join(ASSETS, "wiring.png")
    fig.savefig(path, facecolor="white")
    plt.close(fig)
    print("wrote", path)


def copy_stills():
    for src, dst in (("layout_plan.png", "case_plan.png"),
                     ("button_guide.png", "button_assembly.png")):
        shutil.copyfile(os.path.join(CASE_OUT, src), os.path.join(ASSETS, dst))
        print("copied", dst)


def main():
    os.makedirs(ASSETS, exist_ok=True)
    pinout()
    wiring()
    copy_stills()


if __name__ == "__main__":
    main()
