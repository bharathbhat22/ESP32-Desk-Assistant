"""Generate the screens, demo GIF and supporting artwork for the manual.

All 128x64 pages are drawn with the real Adafruit GFX 5x7 font and the same
coordinates as the firmware draw functions, so the pictures match the device.
Run:  python manual_assets.py
"""
from PIL import Image, ImageDraw, ImageFont
import calendar
import math
import os
import re
import shutil

import face_preview as fp

W, H = 128, 64
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "manual", "assets")
os.makedirs(OUT, exist_ok=True)

# ---------------------------------------------------------------- GFX font
FONT_SRC = (r"C:\Users\bhatb\OneDrive\Documents\Arduino\libraries"
            r"\Adafruit_GFX_Library\src\glcdfont.c")

with open(FONT_SRC, "r", encoding="utf-8", errors="ignore") as fh:
    _hex = re.findall(r"0x([0-9A-Fa-f]{2})", fh.read())
FONT = [int(v, 16) for v in _hex]
assert len(FONT) >= 256 * 5, len(FONT)


def glyph(ch):
    o = (ord(ch) & 0xFF) * 5
    return FONT[o:o + 5]


def text_width(s, size=1):
    return len(s) * 6 * size - size if s else 0


def draw_text(d, x, y, s, size=1, color=1):
    """Adafruit GFX classic font: 5 columns + 1 spacing, bit 0 = top row."""
    for i, ch in enumerate(s):
        for col, bits in enumerate(glyph(ch)):
            for row in range(8):
                if bits & (1 << row):
                    px = x + (i * 6 + col) * size
                    py = y + row * size
                    d.rectangle([px, py, px + size - 1, py + size - 1], fill=color)


def draw_right(d, right_x, y, s, size=1, color=1):
    draw_text(d, right_x - text_width(s, size) + 1, y, s, size, color)


def draw_center(d, y, s, size=1, color=1):
    draw_text(d, (W - text_width(s, size)) // 2, y, s, size, color)


def chip(d, right_x, y, s, on=True):
    w = text_width(s) + 6
    x = right_x - w + 1
    d.rounded_rectangle([x, y, x + w - 1, y + 8], radius=3,
                        fill=1 if on else 0, outline=1, width=1)
    draw_text(d, x + 3, y + 1, s, 1, 0 if on else 1)


def ring(d, cx, cy, r, frac, width=3):
    box = [cx - r, cy - r, cx + r, cy + r]
    d.arc(box, 0, 360, fill=1, width=1)
    if frac > 0:
        d.arc(box, -90, -90 + int(360 * min(1.0, frac)), fill=1, width=width)


def stat_card(d, x, y, w, h, label, value, small=False):
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], radius=4, outline=1)
    draw_text(d, x + 4, y + 3, label)
    tw = text_width(value, 2) if not small else text_width(value)
    draw_text(d, x + w - 4 - tw, y + (12 if not small else 10),
              value, 1 if small else 2)


def sun_icon(d, cx, cy, s):
    d.ellipse([cx - 3 * s, cy - 3 * s, cx + 3 * s, cy + 3 * s], fill=1)
    for i in range(8):
        a = i * math.pi / 4.0
        x1 = cx + round(4.4 * s * math.cos(a))
        y1 = cy + round(4.4 * s * math.sin(a))
        x2 = cx + round(5.8 * s * math.cos(a))
        y2 = cy + round(5.8 * s * math.sin(a))
        d.line([x1, y1, x2, y2], fill=1, width=max(1, s - 1))


def cloud_icon(d, cx, cy, s):
    d.ellipse([cx - 5 * s, cy - 2 * s, cx - s, cy + 2 * s], fill=1)
    d.ellipse([cx + s, cy - 2 * s, cx + 5 * s, cy + 2 * s], fill=1)
    d.ellipse([cx - 3 * s, cy - 5 * s, cx + 3 * s, cy + s], fill=1)
    d.rectangle([cx - 5 * s, cy, cx + 5 * s - 1, cy + 2 * s - 1], fill=1)


def weather_icon(d, x, y, s=2, rain=False):
    """Mirror of drawWeatherIcon/drawSunIcon/drawCloudIcon in the firmware."""
    if rain:
        cx, cy = x + 7 * s, y + 5 * s
        cloud_icon(d, cx, cy, s)
        for i in range(3):
            dx = x + (4 + i * 3) * s
            d.line([dx, y + 9 * s, dx - s, y + 12 * s], fill=1)
    else:
        sun_icon(d, x + 4 * s, y + 4 * s, max(1, s - 1))
        cloud_icon(d, x + 8 * s, y + 7 * s, s)


# ---------------------------------------------------------------- pages
def page_eyes():
    return fp.normal_face(fp.SQUIRCLE_A)


def page_clock():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "FRI 27 JUN")
    draw_right(d, 126, 2, "28 C")
    draw_center(d, 11, "14:35", 4)
    d.rectangle([4, 47, 123, 50], outline=1)
    d.rectangle([5, 48, 5 + int(118 * 0.60), 49], fill=1)
    draw_text(d, 4, 54, "35 SEC")
    draw_right(d, 124, 54, "60% DAY")
    return im


def page_alarm():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "ALARM 1/3")
    chip(d, 126, 0, "ON", True)
    draw_center(d, 9, "07:30", 3)
    tw = text_width("07:30", 3)
    x0 = (W - tw) // 2
    d.rectangle([x0, 34, x0 + 2 * 18 - 3, 35], fill=1)
    draw_center(d, 40, "EVERY DAY")
    draw_center(d, 48, "TAP +1  HOLD FIELD")
    draw_center(d, 56, "HOLD B1 ON/OFF")
    return im


def page_calendar():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_center(d, 0, "JUN 2026")
    draw_right(d, 126, 0, "TODAY")
    for c, ch in enumerate("SMTWTFS"):
        draw_text(d, 1 + c * 18 + (17 - text_width(ch)) // 2, 9, ch)
    # June 2026 starts on Monday
    for i in range(42):
        day = i - 1 + 1
        if day < 1 or day > 30:
            continue
        c, r = i % 7, i // 7
        cx, cy = 1 + c * 18, 16 + r * 8
        if day == 27:
            d.rounded_rectangle([cx, cy, cx + 16, cy + 7], radius=3, fill=1)
            txt = str(day)
            draw_text(d, cx + (17 - text_width(txt)) // 2, cy + 1, txt, 1, 0)
        else:
            txt = str(day)
            draw_text(d, cx + (17 - text_width(txt)) // 2, cy + 1, txt)
    return im


def page_stopwatch():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "STOPWATCH")
    chip(d, 126, 0, "RUN", True)
    ring(d, 19, 33, 15, 0.42)
    draw_right(d, 126, 13, "01:23", 3)
    draw_right(d, 126, 36, ".45", 2)
    draw_center(d, 56, "TAP STOP  B2 LAP")
    return im


def page_timer():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "TIMER")
    chip(d, 126, 0, "RUN", True)
    ring(d, 19, 33, 15, 0.92)
    draw_right(d, 126, 13, "04:37", 3)
    draw_right(d, 126, 36, "SET 05:00")
    draw_center(d, 56, "TAP PAUSE  B2 +1M")
    return im


def page_focus():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "FOCUS")
    chip(d, 126, 0, "WORK", True)
    ring(d, 19, 33, 15, 0.16)
    draw_right(d, 126, 13, "21:04", 3)
    draw_right(d, 126, 36, "2 today")
    for i in range(7):
        bx = 58 + i * 10
        d.rectangle([bx, 44, bx + 6, 53], outline=1)
        val = [1, 2, 0, 3, 1, 2, 2][i]
        if val:
            bh = int(val / 3 * 8) + 1
            d.rectangle([bx + 1, 53 - bh, bx + 5, 52], fill=1)
    draw_center(d, 56, "TAP PAUSE  B2 SKIP")
    return im


def page_weather():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "Bengaluru")
    chip(d, 126, 0, "LIVE", True)
    weather_icon(d, 2, 14, 2)
    draw_text(d, 36, 10, "26", 4)
    draw_text(d, 36 + text_width("26", 4) + 2, 14, "C", 2)
    draw_text(d, 36, 44, "Partly cloudy")
    draw_text(d, 2, 55, "FEELS 28")
    draw_text(d, 58, 55, "RH 62%")
    draw_right(d, 126, 55, "W 12")
    return im


def page_forecast():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "FORECAST")
    chip(d, 126, 0, "AQI 42", True)
    rows = [("TMR", 11, "H29 L21", "72%", True),
            ("+2", 28, "H28 L20", "35%", False),
            ("+3", 45, "H27 L20", "10%", False)]
    for lab, y, temps, rain, wet in rows:
        draw_text(d, 2, y + 3, lab)
        weather_icon(d, 24, y, 1, rain=wet)
        draw_text(d, 42, y + 3, temps)
        draw_right(d, 126, y + 3, rain)
    return im


def page_game():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    for px, gy in ((24, 8), (72, 26), (108, 12)):
        d.rectangle([px, 0, px + 9, gy - 1], fill=1)
        d.rectangle([px, gy + 22, px + 9, 63], fill=1)
    d.rectangle([13, 30, 19, 34], fill=1)
    d.rectangle([2, 2, 12, 9], fill=1)
    draw_text(d, 3, 3, "7", 1, 0)
    return im


def page_settings():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "SETTINGS")
    chip(d, 126, 0, "2X NEXT")
    rows = [("BRIGHTNESS", "80%"), ("CLOCK", "24H"), ("BUZZER", "ON"),
            ("QUIET", "22-7"), ("TIMEZONE", "IST"), ("EXIT", ">")]
    for i, (lab, val) in enumerate(rows):
        y = 9 + i * 8
        if i == 0:
            d.rounded_rectangle([2, y, 125, y + 7], radius=3, fill=1)
            draw_text(d, 7, y + 1, lab, 1, 0)
            draw_text(d, 120 - text_width(val) - 4, y + 1, val, 1, 0)
        else:
            draw_text(d, 7, y + 1, lab)
            draw_text(d, 120 - text_width(val) - 4, y + 1, val)
    draw_center(d, 57, "1X CHANGE HOLD EXIT")
    return im


def page_wifi():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "WI-FI")
    chip(d, 126, 0, "ONLINE", True)
    draw_text(d, 2, 14, "bvb", 2)
    draw_text(d, 2, 32, "IP 10.26.60.253")
    draw_text(d, 2, 43, "RSSI -54 dBm")
    draw_right(d, 126, 43, "GREAT")
    for i in range(4):
        h = 2 + i * 1.2
        d.rectangle([2 + i * 5, 62 - int(h), 2 + i * 5 + 3, 62], fill=1)
    return im


def page_canvas():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    fp.heart(d, 64, 22, 1.7)
    draw_center(d, 48, "HELLO", 2)
    return im


def page_motion():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "MPU6050")
    chip(d, 126, 0, "LIVE", True)
    cx, cy, r = 27, 36, 20
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=1)
    d.ellipse([cx - r + 4, cy - r + 4, cx + r - 4, cy + r - 4], outline=1)
    d.line([cx - 4, cy, cx + 4, cy], fill=1)
    d.line([cx, cy - 4, cx, cy + 4], fill=1)
    px, py = cx + 5, cy - 3
    d.ellipse([px - 4, py - 4, px + 4, py + 4], outline=1)
    d.ellipse([px - 2, py - 2, px + 2, py + 2], fill=1)
    draw_text(d, 54, 10, "ROLL")
    draw_right(d, 126, 17, "3", 2)
    draw_text(d, 54, 36, "PITCH")
    draw_right(d, 126, 43, "-2", 2)
    return im


def page_system():
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    draw_text(d, 2, 2, "SYSTEM")
    draw_right(d, 126, 2, "RSSI -54")
    stat_card(d, 2, 10, 61, 26, "FREE HEAP", "212K")
    stat_card(d, 65, 10, 61, 26, "MIN HEAP", "198K")
    stat_card(d, 2, 37, 61, 26, "UPTIME", "02:14:07", True)
    stat_card(d, 65, 37, 61, 26, "CHIP", "47C")
    return im


PAGES = [
    ("EYES", page_eyes),
    ("CLOCK", page_clock),
    ("ALARM", page_alarm),
    ("CALENDAR", page_calendar),
    ("STOPWATCH", page_stopwatch),
    ("TIMER", page_timer),
    ("FOCUS", page_focus),
    ("WI-FI", page_wifi),
    ("WEATHER", page_weather),
    ("FORECAST", page_forecast),
    ("CANVAS", page_canvas),
    ("MOTION", page_motion),
    ("SYSTEM", page_system),
    ("GAME", page_game),
]


def screen_tour():
    scale = 3
    cols = 4
    pad = 16
    label_h = 20
    tw, th = W * scale, H * scale
    rows = (len(PAGES) + cols - 1) // cols
    out = Image.new("RGB", (cols * tw + (cols + 1) * pad,
                            rows * (th + label_h) + (rows + 1) * pad),
                    (16, 18, 22))
    dr = ImageDraw.Draw(out)
    try:
        lab_font = ImageFont.load_default(size=16)
        note_font = ImageFont.load_default(size=13)
    except Exception:
        lab_font = note_font = ImageFont.load_default()

    for i, (name, fn) in enumerate(PAGES):
        r, c = divmod(i, cols)
        x = pad + c * (tw + pad)
        y = pad + r * (th + label_h + pad)
        tile = fn().resize((tw, th), Image.NEAREST).convert("RGB")
        out.paste(tile, (x, y))
        dr.rectangle([x, y, x + tw - 1, y + th - 1], outline=(60, 68, 78))
        dr.text((x, y + th + 3), name, fill=(235, 238, 242), font=lab_font)

    # FIT the page to a reasonable manual width
    out.thumbnail((1700, 1700), Image.LANCZOS)
    out.save(os.path.join(OUT, "screen_tour.png"))
    print("screen_tour.png", out.size)


# ---------------------------------------------------------------- demo GIF
def blink_face(ry):
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    fp.eye(d, 34, 29, 0, 0, ry, fp.SQUIRCLE_A)
    fp.eye(d, 94, 29, 0, 0, ry, fp.SQUIRCLE_A)
    fp.cheeks(d)
    fp.cat_mouth(d, 64, 49)
    return im


def love_face_pulse(s):
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    fp.heart(d, 34, 29, s)
    fp.heart(d, 94, 29, s)
    fp.cheeks(d)
    fp.smile(d)
    fp.sparkle(d, 8, 10, 2)
    fp.sparkle(d, 120, 10, 2)
    return im


def sleepy_face_z(off):
    im = fp.fresh()
    d = ImageDraw.Draw(im)
    fp.sleepy_eye(d, 34, fp.SQUIRCLE_A)
    fp.sleepy_eye(d, 94, fp.SQUIRCLE_A)
    font = ImageFont.load_default()
    d.text((100, 22 + off), "Z", font=font, fill=1)
    d.text((108, 12 + off), "z", font=font, fill=1)
    fp.cheeks(d)
    return im


def build_gif():
    frames = []
    caps = []

    # idle + two blinks
    for _ in range(10):
        frames.append(fp.normal_face(fp.SQUIRCLE_A)); caps.append("NORMAL")
    for ry in (20, 14, 6, 2):
        frames.append(blink_face(ry)); caps.append("BLINK")
    for ry in (6, 14, 20, 22):
        frames.append(blink_face(ry)); caps.append("BLINK")
    for _ in range(6):
        frames.append(fp.normal_face(fp.SQUIRCLE_A)); caps.append("NORMAL")

    for _ in range(8):
        frames.append(fp.happy_face(fp.SQUIRCLE_A)); caps.append("HAPPY")

    for s in (1.0, 1.08, 1.16, 1.08):
        for _ in range(2):
            frames.append(love_face_pulse(s)); caps.append("LOVE")

    for _ in range(8):
        frames.append(fp.wink_face(fp.SQUIRCLE_A)); caps.append("WINK")

    for off in (0, 1, 2, 3, 4, 4, 3, 2, 1, 0):
        frames.append(sleepy_face_z(off)); caps.append("SLEEPY")

    for _ in range(8):
        frames.append(fp.starstruck_face(fp.SQUIRCLE_A)); caps.append("STARSTRUCK")

    for _ in range(6):
        frames.append(fp.normal_face(fp.SQUIRCLE_A)); caps.append("NORMAL")

    scale = 4
    cap_h = 18
    rgb = []
    try:
        cap_font = ImageFont.load_default(size=13)
    except Exception:
        cap_font = ImageFont.load_default()

    for im, cap in zip(frames, caps):
        big = im.resize((W * scale, H * scale), Image.NEAREST).convert("RGB")
        plate = Image.new("RGB", (W * scale, H * scale + cap_h), (10, 12, 16))
        plate.paste(big, (0, 0))
        d = ImageDraw.Draw(plate)
        d.text(((plate.width - d.textlength(cap, font=cap_font)) / 2, H * scale + 3),
               cap, fill=(150, 230, 190), font=cap_font)
        rgb.append(plate)

    path = os.path.join(OUT, "face_demo.gif")
    rgb[0].save(path, save_all=True, append_images=rgb[1:], duration=110,
                loop=0, optimize=True, disposal=2)
    print("face_demo.gif", len(rgb), "frames")


def expressions_sheet():
    try:
        font = ImageFont.load_default(size=26)
    except Exception:
        font = ImageFont.load_default()

    scale, cols, pad, label_h = 3, 4, 12, 38
    tiles = []
    for name, fn in fp.FACE_FNS:
        face = fn(fp.SQUIRCLE_A).resize((W * scale, H * scale), Image.NEAREST).convert("RGB")
        tile = Image.new("RGB", (face.width + pad * 2, face.height + pad + label_h), (18, 18, 22))
        tile.paste(face, (pad, pad))
        dr = ImageDraw.Draw(tile)
        tw = dr.textlength(name, font=font)
        dr.text((pad + max(0, (face.width - tw) / 2), face.height + pad + 6),
                name, fill=(240, 242, 245), font=font)
        tiles.append(tile)

    tw, th = tiles[0].size
    rows = (len(tiles) + cols - 1) // cols
    out = Image.new("RGB", (cols * tw + (cols + 1) * pad,
                            rows * th + (rows + 1) * pad), (12, 12, 15))
    for i, tile in enumerate(tiles):
        r, c = divmod(i, cols)
        out.paste(tile, (pad + c * (tw + pad), pad + r * (th + pad)))

    out.save(os.path.join(OUT, "expressions.png"))
    print("expressions.png", out.size)


def copy_stills():
    base = os.path.dirname(os.path.abspath(__file__))
    case = os.path.join(os.path.expanduser("~"), "Downloads",
                        "ESP32_Desk_Case_C3", "out")
    pairs = [
        (os.path.join(base, "wiring_guide.png"), "wiring.png"),
        (os.path.join(base, "c3_pinout.png"), "pinout.png"),
        # Generated by the case project, not by this script.
        (os.path.join(case, "button_guide.png"), "button_assembly.png"),
        (os.path.join(case, "layout_plan.png"), "case_plan.png"),
    ]
    for src, dst in pairs:
        if os.path.exists(src):
            shutil.copyfile(src, os.path.join(OUT, dst))
            print("copied", dst)
        else:
            print("missing", src)


if __name__ == "__main__":
    copy_stills()
    expressions_sheet()
    screen_tour()
    build_gif()
    try:
        from case_iso import render as render_case
        render_case()
    except Exception as exc:  # cadquery or the case folder is missing
        print("case_iso.png not rebuilt:", exc)
