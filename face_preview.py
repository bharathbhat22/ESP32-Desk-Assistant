"""Render 128x64 OLED face mockups for the desk assistant.

Pixel-accurate previews of the current firmware faces and three
rounded-square ("squircle") redesigns, so a style can be picked
before touching the firmware.
"""

from PIL import Image, ImageDraw, ImageFont
import math

W, H = 128, 64
SCALE = 4


def fresh():
    return Image.new("1", (W, H), 0)


def rrect(d, x, y, w, h, r, c=1):
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], radius=r, fill=c)


def ell(d, cx, cy, rx, ry, c=1):
    d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=c)


def px(d, x, y, c=1):
    d.point((x, y), fill=c)


def line(d, x1, y1, x2, y2, w=1, c=1):
    d.line([x1, y1, x2, y2], fill=c, width=w)


def blush(d, cx, cy):
    for y in range(-2, 3):
        half = 3 if abs(y) == 2 else 5
        for x in range(-half, half + 1):
            if (x + y) % 2 == 0:
                px(d, cx + x, cy + y)


def cheeks(d):
    blush(d, 17, 50)
    blush(d, 111, 50)


def smile(d):
    line(d, 55, 49, 61, 54, 2)
    line(d, 61, 54, 67, 54, 2)
    line(d, 67, 54, 73, 49, 2)


def cat_mouth(d, cx, cy):
    line(d, cx - 5, cy - 1, cx - 2, cy + 1, 1)
    line(d, cx - 2, cy + 1, cx, cy - 1, 1)
    line(d, cx, cy - 1, cx + 2, cy + 1, 1)
    line(d, cx + 2, cy + 1, cx + 5, cy - 1, 1)


def sparkle(d, cx, cy, r):
    line(d, cx - r, cy, cx + r, cy, 1)
    line(d, cx, cy - r, cx, cy + r, 1)


def closed_eye(d, cx, cy):
    line(d, cx - 18, cy + 2, cx, cy - 3, 3)
    line(d, cx, cy - 3, cx + 18, cy + 2, 3)


def heart(d, cx, cy, s):
    r = round(6 * s)
    dx = round(5 * s)
    dy = round(3 * s)
    w = round(11 * s)
    h = round(15 * s)
    d.ellipse([cx - dx - r, cy - dy - r, cx - dx + r, cy - dy + r], fill=1)
    d.ellipse([cx + dx - r, cy - dy - r, cx + dx + r, cy - dy + r], fill=1)
    d.polygon([(cx - w, cy), (cx + w, cy), (cx, cy + h)], fill=1)


# ---------------------------------------------------------------- eye styles
# kind: "ellipse" = current firmware, "rrect" = rounded square
CURRENT = dict(kind="ellipse", w=20, h=22, r=0, prx=7, pry=9, hi="two")
SQUIRCLE_A = dict(kind="rrect", w=20, h=22, r=12, prx=8, pry=10, hi="glossy")
SQUIRCLE_B = dict(kind="rrect", w=19, h=21, r=13, prx=9, pry=11, hi="glossy")
CAPSULE_C = dict(kind="rrect", w=17, h=23, r=17, prx=8, pry=11, hi="glossy")


def eye(d, cx, cy, pupil_dx=0, pupil_dy=0, ry=22, st=CURRENT):
    """Draw one eye. ry is the half-height (22 = fully open)."""
    if ry <= 3:
        closed_eye(d, cx, cy)
        return

    h = 2 * ry
    if st["kind"] == "ellipse":
        ell(d, cx, cy, st["w"], ry)
    else:
        w = 2 * st["w"]
        r = min(st["r"], h // 2)
        rrect(d, cx - st["w"], cy - ry, w, h, r)

    pry = max(2, round(st["pry"] * ry / 22))
    max_dy = max(0, ry - pry - 1)
    dx = max(-10, min(10, pupil_dx))
    dy = max(-max_dy, min(max_dy, min(7, max(-7, pupil_dy))))

    ell(d, cx + dx, cy + dy, 8, pry + 1, 0)

    if ry > 9:
        if st["hi"] == "two":
            ell(d, cx + dx - 3, cy + dy - 4, 2, 2)
            px(d, cx + dx + 4, cy + dy + 3)
        else:
            ell(d, cx + dx - 3, cy + dy - 4, 2, 2)
            px(d, cx + dx + 4, cy + dy + 3)
            px(d, cx + dx + 5, cy + dy + 2)


# ---------------------------------------------------------------- faces
def normal_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 29, 0, 0, 22, st)
    eye(d, 94, 29, 0, 0, 22, st)
    cheeks(d)
    cat_mouth(d, 64, 49)
    return im


def fume(d, cx, cy, r):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=1, width=1)
    d.ellipse([cx + r + 2 - r, cy - r - r, cx + r + 2 + r, cy - r + r], outline=1, width=1)


def happy_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    for cx in (34, 94):
        line(d, cx - 18, 40, cx - 11, 31, 3)
        line(d, cx - 11, 31, cx, 27, 3)
        line(d, cx, 27, cx + 11, 31, 3)
        line(d, cx + 11, 31, cx + 18, 40, 3)
    cheeks(d)
    smile(d)
    sparkle(d, 8, 10, 2)
    sparkle(d, 120, 10, 2)
    return im


def angry_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 34, 0, 0, 18, st)
    eye(d, 94, 34, 0, 0, 18, st)
    line(d, 14, 21, 54, 27, 5, 0)
    line(d, 74, 27, 114, 21, 5, 0)
    fume(d, 9, 8, 2)
    fume(d, 103, 8, 2)
    line(d, 57, 55, 63, 51, 2)
    line(d, 63, 51, 69, 51, 2)
    line(d, 69, 51, 75, 55, 2)
    cheeks(d)
    return im


def surprised_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 31, 0, 0, 23, st)
    eye(d, 94, 31, 0, 0, 23, st)
    d.ellipse([60, 51, 68, 59], outline=1, width=1)
    cheeks(d)
    sparkle(d, 9, 7, 2)
    sparkle(d, 119, 7, 2)
    return im


def sleepy_eye(d, cx, st):
    rrect(d, cx - 20, 16, 41, 41, 12)
    d.rectangle([cx - 21, 15, cx + 22, 33], fill=0)
    ell(d, cx, 39, 6, 6, 0)
    line(d, cx - 19, 33, cx + 19, 33, 3)


def sleepy_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    sleepy_eye(d, 34, st)
    sleepy_eye(d, 94, st)
    font = ImageFont.load_default()
    d.text((100, 22), "Z", font=font, fill=1)
    d.text((108, 12), "z", font=font, fill=1)
    cheeks(d)
    return im


def love_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    heart(d, 34, 29, 1.0)
    heart(d, 94, 29, 1.0)
    cheeks(d)
    smile(d)
    sparkle(d, 8, 10, 2)
    sparkle(d, 120, 10, 2)
    return im


def wink_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 29, 0, 0, 22, st)
    line(d, 76, 32, 94, 24, 3)
    line(d, 94, 24, 112, 32, 3)
    cheeks(d)
    line(d, 52, 49, 60, 54, 2)
    line(d, 60, 54, 70, 54, 2)
    line(d, 70, 54, 78, 48, 2)
    sparkle(d, 119, 14, 2)
    return im


def confused_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 32, -2, 0, 18, st)
    eye(d, 94, 32, 2, 0, 15, st)
    line(d, 84, 11, 108, 6, 2)
    font = ImageFont.load_default()
    d.text((118, 4), "?", font=font, fill=1)
    line(d, 54, 52, 60, 50, 2)
    line(d, 60, 50, 66, 53, 2)
    line(d, 66, 53, 74, 51, 2)
    cheeks(d)
    return im


def crying_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 32, 0, 0, 18, st)
    eye(d, 94, 32, 0, 0, 18, st)

    for x in (28, 40, 88, 100):
        ell(d, x, 48, 2, 2)
        px(d, x, 45)
    line(d, 52, 55, 58, 51, 2)
    line(d, 58, 51, 70, 51, 2)
    line(d, 70, 51, 76, 55, 2)
    cheeks(d)
    return im


def cool_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    if st["kind"] == "ellipse":
        for x in (14, 74):
            d.rectangle([x, 19, x + 39, 38], outline=1, width=2)
    else:
        for x in (14, 74):
            d.rounded_rectangle([x, 19, x + 39, 38], radius=7, fill=0)
            d.rounded_rectangle([x, 19, x + 39, 38], radius=7, outline=1, width=2)
    line(d, 54, 27, 74, 27, 2)
    line(d, 14, 27, 4, 22, 2)
    line(d, 114, 27, 124, 22, 2)
    for x in (21, 81):
        px(d, x, 24)
        px(d, x + 1, 25)
        px(d, x + 2, 24)
        px(d, x + 1, 23)
    line(d, 50, 50, 60, 54, 2)
    line(d, 60, 54, 72, 52, 2)
    cheeks(d)
    return im


def star_pupil(d, cx, cy):
    for i in range(4):
        a = i * (math.pi / 2)
        a1 = a - 0.4
        a2 = a + 0.4
        tip = (cx + round(8 * math.cos(a)), cy + round(8 * math.sin(a)))
        b1 = (cx + round(3 * math.cos(a1)), cy + round(3 * math.sin(a1)))
        b2 = (cx + round(3 * math.cos(a2)), cy + round(3 * math.sin(a2)))
        d.polygon([tip, b1, b2], fill=0)
    ell(d, cx, cy, 2, 2, 0)


def starstruck_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    if st["kind"] == "ellipse":
        for cx in (34, 94):
            ell(d, cx, 29, 20, 22)
    else:
        rrect(d, 14, 7, 41, 45, 12)
        rrect(d, 74, 7, 41, 45, 12)
    star_pupil(d, 34, 29)
    star_pupil(d, 94, 29)
    ell(d, 30, 23, 2, 2)
    ell(d, 90, 23, 2, 2)
    sparkle(d, 10, 10, 2)
    sparkle(d, 118, 10, 2)
    sparkle(d, 6, 50, 2)
    sparkle(d, 122, 50, 2)
    cheeks(d)
    smile(d)
    return im


def lid_over_eye(d, cx, cy, ry, cover):
    """Black slab over the top of an eye, leaving a white lash line."""
    if cover <= 0:
        return
    d.rectangle([cx - 21, cy - ry - 1, cx + 21, cy - ry + cover], fill=0)
    line(d, cx - 19, cy - ry + cover, cx + 19, cy - ry + cover, 1)


def bored_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 33, 0, 2, 20, st)
    eye(d, 94, 33, 0, 2, 20, st)
    lid_over_eye(d, 34, 33, 20, 10)
    lid_over_eye(d, 94, 33, 20, 10)
    line(d, 58, 52, 70, 52, 2)
    cheeks(d)
    return im


def excited_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 27, 0, 0, 24, st)
    eye(d, 94, 27, 0, 0, 24, st)
    d.rounded_rectangle([55, 44, 73, 57], radius=7, outline=1, width=1)
    ell(d, 64, 55, 3, 3)
    cheeks(d)
    sparkle(d, 8, 9, 2)
    sparkle(d, 120, 9, 2)
    sparkle(d, 64, 6, 1)
    return im


def suspicious_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 31, -2, 0, 15, st)
    eye(d, 94, 31, 2, 0, 17, st)
    line(d, 78, 11, 108, 7, 2)
    line(d, 56, 53, 72, 50, 2)
    cheeks(d)
    return im


def spiral(d, cx, cy, rx, ry, turns=2.5):
    pts = []
    for i in range(40):
        a = i * (turns * 2 * math.pi) / 39
        r = i / 39
        pts.append((cx + round(rx * r * math.cos(a)), cy + round(ry * r * math.sin(a))))
    d.line(pts, fill=0, width=2)


def dizzy_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    for cx in (34, 94):
        ell(d, cx, 30, 19, 21)
        spiral(d, cx, 30, 14, 15)
    for cx in (12, 116):
        for dx, dy in ((0, -4), (4, 0), (0, 4), (-4, 0)):
            line(d, cx, 12, cx + dx, 12 + dy, 1)
    cheeks(d)
    d.ellipse([60, 49, 68, 57], outline=1, width=1)
    return im


def shy_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 28, -3, 5, 18, st)
    eye(d, 94, 28, 3, 5, 18, st)
    for x, y in ((15, 48), (19, 51), (113, 48), (109, 51)):
        blush(d, x, y)
    cat_mouth(d, 64, 50)
    ell(d, 120, 15, 2, 3)
    px(d, 120, 11)
    sparkle(d, 9, 10, 2)
    return im


def smug_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 32, 3, 1, 18, st)
    eye(d, 94, 32, 3, 1, 18, st)
    lid_over_eye(d, 34, 32, 18, 5)
    lid_over_eye(d, 94, 32, 18, 7)
    line(d, 52, 51, 61, 55, 2)
    line(d, 61, 55, 74, 49, 2)
    cheeks(d)
    sparkle(d, 119, 14, 2)
    return im


def anxious_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 31, 0, 1, 17, st)
    eye(d, 94, 31, 0, 1, 17, st)
    line(d, 20, 13, 48, 9, 2)
    line(d, 80, 9, 108, 13, 2)
    line(d, 54, 53, 60, 50, 2)
    line(d, 60, 50, 66, 53, 2)
    line(d, 66, 53, 74, 50, 2)
    ell(d, 118, 18, 2, 3)
    px(d, 118, 14)
    cheeks(d)
    return im


def relieved_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    line(d, 15, 31, 34, 36, 3)
    line(d, 34, 36, 53, 31, 3)
    line(d, 75, 31, 94, 36, 3)
    line(d, 94, 36, 113, 31, 3)
    cheeks(d)
    cat_mouth(d, 64, 50)
    font = ImageFont.load_default()
    d.text((98, 14), "~", font=font, fill=1)
    sparkle(d, 10, 12, 2)
    return im


def proud_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    for cx in (34, 94):
        line(d, cx - 18, 40, cx - 11, 31, 3)
        line(d, cx - 11, 31, cx, 27, 3)
        line(d, cx, 27, cx + 11, 31, 3)
        line(d, cx + 11, 31, cx + 18, 40, 3)
    cheeks(d)
    smile(d)
    pts = [(52, 9)]
    for x, y in ((56, 4), (60, 9), (64, 4), (68, 9), (72, 4), (76, 9)):
        pts.append((x, y))
    d.line(pts, fill=1, width=2)
    line(d, 52, 9, 76, 9, 1)
    sparkle(d, 9, 12, 2)
    sparkle(d, 119, 12, 2)
    return im


def curious_face(st):
    im = normal_face(st)
    d = ImageDraw.Draw(im)
    line(d, 19, 6, 47, 3, 2)
    line(d, 80, 5, 108, 5, 2)
    font = ImageFont.load_default()
    d.text((61, 1), "?", font=font, fill=1)
    return im


def playful_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 29, 0, 0, 22, st)
    eye(d, 94, 29, 0, 0, 22, st)
    cheeks(d)
    smile(d)
    d.rounded_rectangle([60, 53, 68, 59], radius=3, fill=1)
    px(d, 63, 56, 0)
    px(d, 64, 56, 0)
    sparkle(d, 8, 9, 2)
    sparkle(d, 120, 9, 2)
    return im


def grumpy_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 34, 0, 1, 17, st)
    eye(d, 94, 34, 0, 1, 17, st)
    lid_over_eye(d, 34, 34, 17, 6)
    lid_over_eye(d, 94, 34, 17, 6)
    line(d, 57, 54, 63, 51, 2)
    line(d, 63, 51, 71, 54, 2)
    cheeks(d)
    fume(d, 112, 9, 2)
    return im


def hopeful_face(st):
    im = fresh()
    d = ImageDraw.Draw(im)
    eye(d, 34, 30, 0, -4, 22, st)
    eye(d, 94, 30, 0, -4, 22, st)
    line(d, 56, 51, 64, 55, 2)
    line(d, 64, 55, 72, 51, 2)
    cheeks(d)
    sparkle(d, 8, 10, 2)
    sparkle(d, 120, 10, 2)
    sparkle(d, 64, 7, 1)
    return im


FACE_FNS = [
    ("Normal", normal_face),
    ("Happy", happy_face),
    ("Angry", angry_face),
    ("Surprised", surprised_face),
    ("Sleepy", sleepy_face),
    ("Love", love_face),
    ("Wink", wink_face),
    ("Confused", confused_face),
    ("Crying", crying_face),
    ("Cool", cool_face),
    ("Starstruck", starstruck_face),
    ("Bored", bored_face),
    ("Excited", excited_face),
    ("Suspicious", suspicious_face),
    ("Dizzy", dizzy_face),
    ("Shy", shy_face),
    ("Smug", smug_face),
    ("Anxious", anxious_face),
    ("Relieved", relieved_face),
    ("Proud", proud_face),
    ("Curious", curious_face),
    ("Playful", playful_face),
    ("Grumpy", grumpy_face),
    ("Hopeful", hopeful_face),
]


# ---------------------------------------------------------------- layout
def tile(img, label, font, big=False):
    inner = img.resize((W * SCALE, H * SCALE), Image.NEAREST).convert("RGB")
    pad = 10
    lh = 22
    out = Image.new("RGB", (inner.width + pad * 2, inner.height + pad * 2 + lh), (18, 18, 22))
    out.paste(inner, (pad, pad))
    dr = ImageDraw.Draw(out)
    dr.text((pad, pad + inner.height + 3), label, fill=(235, 235, 240), font=font)
    return out


def strip(items, cols, font, gap=10, bg=(12, 12, 15)):
    tiles = [tile(im, lab, font) for lab, im in items]
    tw, th = tiles[0].size
    rows = (len(tiles) + cols - 1) // cols
    out = Image.new("RGB", (cols * tw + (cols + 1) * gap,
                            rows * th + (rows + 1) * gap), bg)
    for i, t in enumerate(tiles):
        r, c = divmod(i, cols)
        out.paste(t, (gap + c * (tw + gap), gap + r * (th + gap)))
    return out


def main():
    try:
        font = ImageFont.load_default(size=15)
        head = ImageFont.load_default(size=22)
    except Exception:
        font = ImageFont.load_default()
        head = font

    # 1. Eye-style candidates on the normal face.
    style_items = [
        ("Current (ellipse)", normal_face(CURRENT)),
        ("A - squircle r12", normal_face(SQUIRCLE_A)),
        ("B - soft r13", normal_face(SQUIRCLE_B)),
        ("C - capsule", normal_face(CAPSULE_C)),
    ]

    # 2. All expressions in style A.
    face_items = [(lab, fn(SQUIRCLE_A)) for lab, fn in FACE_FNS]

    # Compose the page.
    a = strip(style_items, 4, font)
    b = strip(face_items, 4, font)

    margin = 24
    title_h = 34
    page = Image.new("RGB", (max(a.width, b.width) + margin * 2,
                             a.height + b.height + title_h * 2 + margin * 2),
                     (12, 12, 15))
    dr = ImageDraw.Draw(page)
    dr.text((margin, margin), "Eye style candidates", fill=(255, 255, 255), font=head)
    page.paste(a, (margin, margin + title_h))
    y = margin + title_h + a.height + 18
    dr.text((margin, y), "All 11 expressions in style A", fill=(255, 255, 255), font=head)
    page.paste(b, (margin, y + title_h))

    out = r"C:\Users\bhatb\OneDrive\Documents\Default Project\face_preview.png"
    page.save(out)
    print(out, page.size)


if __name__ == "__main__":
    main()
