"""
ESP32 desk assistant - 3D printable case for the ESP32-C3 CORE board
====================================================================
No battery, no BMS, no boost converter. USB power only.

Parts (all in out/)
  cover.step/stl  - shell: OLED window (front), touch heart (top), two
                    button holes (top), buzzer pocket + grille (top-back),
                    USB opening (right wall). PRINT UPSIDE-DOWN (top on bed).
  base.step/stl   - bottom plate: ESP32-C3 CORE cradle, MPU6050 recess,
                    vents, 4 countersunk M3 holes. PRINT FLAT.
  plunger.step/stl- cap for a 6x6 mm tactile switch. PRINT 2x, flange down.
  buttons.stl     - two plungers side by side, one job.

Coordinate system (mm)
  X = left -> right (seen from the front), Y = front -> back, Z = up.
  The INSIDE of the case starts at x=0, y=0 (inner face of left / front wall).
  z = 0 is the desk.

Electronics this is cut for
  ESP32-C3 CORE "contracted version" (21.0 x 51.0, micro-USB on a short
  edge).  The 51 mm board runs the full width of the case, so it sits
  forward under the button towers; the MPU moves behind it.
  0.96" SSD1306 I2C OLED (PCB 27.3 x 27.8, glass 26.7 x 19.3)
  MPU6050 GY-521 (21.2 x 16.4)
  TTP223 touch module (15 x 11)
  2x 6x6 mm tactile switch, both on the top
  active buzzer module 34.28 x 13.29 x 11.5 (3-pin, transistor drive)

Run:  python esp32_desk_case_c3.py      (needs: pip install cadquery)
Measure your modules and edit the PARAMETERS block before printing.
"""
import math
import os
import cadquery as cq

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")
os.makedirs(OUT, exist_ok=True)

# =====================================================================
# PARAMETERS  (mm)
# =====================================================================
LIGHT = True

WALL = 1.6 if LIGHT else 2.0         # side walls
TOP_T = 1.6 if LIGHT else 2.0        # top thickness
BASE_T = 2.5                         # base plate (countersink needs >= 2.2)
FIT = 0.25                           # base-plate-to-wall clearance per side

IN_W, IN_D = 54.0, 48.0              # inside width / depth
OUT_H = 42.0                         # overall height
CEIL = OUT_H - TOP_T                 # underside of the top (z)
R_OUT, R_IN = 6.0, 4.0               # plan-view corner radii
TOP_CHAMFER = 2.0                    # 45 deg top edge

# --- ESP32-C3 CORE, contracted version (21.0 x 51.0), micro-USB on a
#     short edge.  The board lies flat in a shallow recess, runs nearly the
#     full inside width and sits forward under the button towers; the USB
#     end is through the right wall.
ESP_L, ESP_W, ESP_T = 51.0, 21.0, 1.6
ESP_Y0 = 8.2                         # front edge of the board (y)
ESP_X1 = IN_W - 0.5                  # USB end, 0.5 mm from the right wall
ESP_X0 = ESP_X1 - ESP_L              # 2.5, 2.5 mm to the left wall
ESP_YC = ESP_Y0 + ESP_W / 2          # 18.7
ESP_Z0 = BASE_T - 0.5                # board sits 0.5 mm into the base recess
ESP_ZT = ESP_Z0 + ESP_T              # 3.6
ESP_RECESS = 0.5                     # recess depth in the base
MOD_PCB_T = 2.6                      # tallest part on the module
USB_H = 3.0                          # micro-USB shell (USB-C also fits)
# Wall opening for the cable: a CLOSED rounded slot centred on the USB
# receptacle. 9.0 x 4.0 clears the micro-USB shell on the CORE board (and
# a USB-C shell); the overmould stays outside.  The wall stays closed
# under the connector.
USB_CUT_W, USB_CUT_H = 9.0, 4.0
USB_CUT_ZC = ESP_ZT + USB_H / 2      # 5.10 = centre of the shell
# The board sits 0.5 mm from the wall.  Recess the inner face so the metal
# shell and the plug's shoulder have room and cannot push the board back.
USB_RELIEF_D = 0.8                   # extra depth cut into the wall's inside
USB_RELIEF_M = 1.5                   # relief margin around the opening

# --- 0.96" SSD1306 module (4-pin I2C), glass forward, header at the bottom
OLED_W, OLED_H, OLED_PCB_T = 27.3, 27.8, 1.6
GLASS_W, GLASS_H, GLASS_T = 26.7, 19.3, 1.5
OLED_Z0 = BASE_T                    # OLED rests on the base plate
OLED_WIN_XC = IN_W / 2
OLED_FIT = 0.6                      # channel clearance PER SIDE (was 0.25)
OLED_BACK_CLEAR = 0.8               # extra depth behind the PCB (tape)
# Position the window from the LIT area, not from the glass: measure on your
# module how far the bottom of the lit rectangle is above the PCB bottom
# edge (10 mm on the probots 0.96" module; many modules are 8.5-11 mm).
OLED_ACTIVE_W, OLED_ACTIVE_H = 21.7, 10.9
OLED_ACTIVE_BOTTOM = 10.0
WIN_W, WIN_H = OLED_ACTIVE_W + 2.8, OLED_ACTIVE_H + 3.1   # 24.5 x 14.0
WIN_ZC = OLED_Z0 + OLED_ACTIVE_BOTTOM + OLED_ACTIVE_H / 2
VISOR_W, VISOR_H, VISOR_R, VISOR_D = 42.0, 26.0, 7.0, 0.8

# --- MPU6050 GY-521 (21.2 x 16.4) lying flat, X-arrow to the FRONT,
#     in its own snap-in cradle BEHIND the 51 mm ESP32 board
MPU_L, MPU_W = 21.2, 16.4
MPU_XC = IN_W / 2                    # 27.0, centred: x = 16.4 .. 37.6
MPU_Y0 = 30.2                        # front edge of the board (y)
MPU_DEPTH = 1.0                      # recess depth in the base
MPU_GAP = 0.15                       # pocket clearance per side

# --- TTP223 touch module (15 x 11), pad side UP against the top
TT_L, TT_W = 15.0, 11.0
TT_XC, TT_YC = IN_W / 2, 22.5
TT_POCKET_H = 4.0                    # clearance for the module body
TT_THIN = 1.0                        # plastic left over the pad

# --- two 6x6 mm tactile switches, both pressed from the top
#     The switch body sits in a press-fit socket (glue is optional).  The
#     plunger is CAPTIVE WITHOUT GLUE: its flange stays under the lid, the
#     exposed shaft comes up through the lid hole.  The switch spring pushes
#     the plunger back up until the flange touches the lid underside.
BUTTONS = [(11.5, 11.5), (42.5, 11.5)]
SW_BODY, SW_BODY_T = 6.2, 3.5
SW_STEM_ABOVE = 1.5                  # 6x6x5 -> 1.5, 6x6x7 -> 3.5
PL_SHAFT_D = 6.0                     # exposed press button
PL_HOLE_D = 6.4                      # through-hole in the lid
PL_FLANGE_D = 8.4                    # captive flange under the lid
PL_GUIDE_D = 8.8                     # bore that guides the flange
PL_OUT = 2.8                         # exposed above the lid at rest
BT_CAGE_R = 6.3                      # outer radius of the button tower
BT_BODY_TOP = CEIL - 4.3             # switch body top = underside of shoulder
BT_STEM_TOP = BT_BODY_TOP + SW_STEM_ABOVE
BT_FLANGE_T = CEIL - BT_STEM_TOP     # 2.8 for a 6x6x5, 0.8 for a 6x6x7
BT_SHAFT_LEN = TOP_T + PL_OUT        # length above the flange
BT_RING_T = 0.8                      # shoulder ring under the flange guide
BT_TUBE_BOT = BT_BODY_TOP - SW_BODY_T - 0.6   # 0.6 below the switch body
SW_RIB = 0.2                         # press-fit rib protrusion

# --- 3-pin transistor active buzzer module, 34.28 x 13.29 x 11.5
BUZ_L, BUZ_W, BUZ_H = 34.28, 13.29, 11.5
BUZ_XC = IN_W / 2
BUZ_Y0 = 30.8                        # front edge of the module (y)
BUZ_WALL = 1.0                       # pocket wall
BUZ_GAP = 0.5                        # clearance around the module
BUZ_POCKET_H = BUZ_H + 0.4
GRILLE_PITCH, GRILLE_D = 3.6, 2.2
GRILLE_COLS, GRILLE_ROWS = 9, 3
GRILLE_YC = BUZ_Y0 + BUZ_W / 2

# --- fasteners
BOSS_R = 3.0                         # 3.0 so the front bosses clear the board
BOSS_IN = 4.8
PILOT_D = 2.5                        # M3 self-tapping
PILOT_DEPTH = 12.0
BOSS_TOP = (BASE_T + PILOT_DEPTH + 2.0) if LIGHT else None
CORNER_RIB = 1.5
SCREW_D, CSK_D = 3.4, 6.6

BOSSES = [(BOSS_IN, BOSS_IN), (IN_W - BOSS_IN, BOSS_IN),
          (BOSS_IN, IN_D - BOSS_IN), (IN_W - BOSS_IN, IN_D - BOSS_IN)]

# =====================================================================
# HELPERS
# =====================================================================
def box(x0, x1, y0, y1, z0, z1):
    return (cq.Workplane("XY")
            .box(x1 - x0, y1 - y0, z1 - z0, centered=False)
            .translate((x0, y0, z0)))

def rbox(x0, x1, y0, y1, z0, z1, r):
    return box(x0, x1, y0, y1, z0, z1).edges("|Z").fillet(r)

def cyl_z(x, y, z0, z1, d):
    return (cq.Workplane("XY").circle(d / 2).extrude(z1 - z0)
            .translate((x, y, z0)))

def countersink(x, y, z0, depth):
    """cone, wide at z0, narrowing upward - cut it from the bottom face."""
    return (cq.Workplane("XY").workplane(offset=z0)
            .circle(CSK_D / 2).workplane(offset=depth)
            .circle(SCREW_D / 2).loft())

def frustum_y(y0, y1, xc, zc, w0, h0, w1, h1):
    """rectangular frustum along +Y: w0 x h0 at y0  ->  w1 x h1 at y1"""
    def rect(y, w, h):
        pts = [cq.Vector(xc - w/2, y, zc - h/2), cq.Vector(xc + w/2, y, zc - h/2),
               cq.Vector(xc + w/2, y, zc + h/2), cq.Vector(xc - w/2, y, zc + h/2)]
        return cq.Wire.makePolygon(pts, close=True)
    return cq.Workplane("XY").add(
        cq.Solid.makeLoft([rect(y0, w0, h0), rect(y1, w1, h1)]))

def heart_pts(width, n=90):
    s = width / 32.0
    pts = []
    for i in range(n):
        t = 2 * math.pi * i / n
        x = 16 * math.sin(t) ** 3
        y = (13 * math.cos(t) - 5 * math.cos(2*t)
             - 2 * math.cos(3*t) - math.cos(4*t) + 2.5)
        pts.append((x * s, y * s))
    return pts

# =====================================================================
# COVER
# =====================================================================
def make_cover():
    outer = (box(-WALL, IN_W + WALL, -WALL, IN_D + WALL, 0, OUT_H)
             .edges("|Z").fillet(R_OUT)
             .faces(">Z").edges().chamfer(TOP_CHAMFER))
    inner = rbox(0, IN_W, 0, IN_D, -1, CEIL, R_IN)
    c = outer.cut(inner)

    # ---- screw bosses, tied into the corners ---------------------------
    boss_top = CEIL + 0.1 if BOSS_TOP is None else BOSS_TOP

    for (bx, by) in BOSSES:
        c = c.union(cyl_z(bx, by, BASE_T, boss_top, 2 * BOSS_R))
        cx0, cx1 = (0, bx) if bx < IN_W / 2 else (bx, IN_W)
        cy0, cy1 = (0, by) if by < IN_D / 2 else (by, IN_D)
        c = c.union(box(cx0, cx1, cy0, cy1, BASE_T, boss_top))

        # LIGHT: above the screw, carry the corner to the ceiling with a
        # thin L-rib instead of a solid column.
        if BOSS_TOP is not None:
            rx0, rx1 = (0, CORNER_RIB) if bx < IN_W / 2 else (IN_W - CORNER_RIB, IN_W)
            ry0, ry1 = (0, CORNER_RIB) if by < IN_D / 2 else (IN_D - CORNER_RIB, IN_D)
            c = c.union(box(rx0, rx1, cy0, cy1, BOSS_TOP, CEIL + 0.1))
            c = c.union(box(cx0, cx1, ry0, ry1, BOSS_TOP, CEIL + 0.1))

    # ---- OLED slide-in channel (inserted from below) -------------------
    slot_w = OLED_W + 2 * OLED_FIT
    sx0, sx1 = OLED_WIN_XC - slot_w / 2, OLED_WIN_XC + slot_w / 2
    lip_y0 = GLASS_T + OLED_PCB_T + OLED_BACK_CLEAR
    lip_y1 = lip_y0 + 1.0
    rz0 = OLED_Z0 + 2.0
    c = c.union(box(sx0 - 1.5, sx0, 0, lip_y1, rz0, CEIL + 0.1))       # side rails
    c = c.union(box(sx1, sx1 + 1.5, 0, lip_y1, rz0, CEIL + 0.1))
    c = c.union(box(sx0, sx0 + 1.5, lip_y0, lip_y1, rz0, CEIL + 0.1))  # back lips
    c = c.union(box(sx1 - 1.5, sx1, lip_y0, lip_y1, rz0, CEIL + 0.1))
    stop_z = OLED_Z0 + OLED_H + 0.3                                     # top stops
    c = c.union(box(sx0, sx0 + 2.0, 0, lip_y0, stop_z, CEIL + 0.1))
    c = c.union(box(sx1 - 2.0, sx1, 0, lip_y0, stop_z, CEIL + 0.1))

    # ---- touch module pocket (pad glued to the 1 mm lid) ----------------
    pw, pd = TT_L + 0.4, TT_W + 0.4
    px0, px1 = TT_XC - pw / 2, TT_XC + pw / 2
    py0, py1 = TT_YC - pd / 2, TT_YC + pd / 2
    c = c.union(box(px0 - 1.2, px1 + 1.2, py0 - 1.2, py1 + 1.2,
                    CEIL - TT_POCKET_H, OUT_H - TT_THIN))
    c = c.cut(box(px0, px1, py0, py1,
                  CEIL - TT_POCKET_H - 1, OUT_H - TT_THIN))
    c = c.cut(box(px1 - 0.2, px1 + 1.4, TT_YC - 4, TT_YC + 4,
                  CEIL - TT_POCKET_H - 0.5, CEIL + 0.2))      # wire notch

    # ---- two top buttons: tower + press-fit switch socket + captive cap --
    for (bx, by) in BUTTONS:
        # solid tower hanging from the lid
        c = c.union(cyl_z(bx, by, BT_TUBE_BOT, CEIL + 0.1, 2 * BT_CAGE_R))
        # 6.2 mm square socket for the switch body (inserted from below)
        c = c.cut(box(bx - SW_BODY / 2, bx + SW_BODY / 2,
                      by - SW_BODY / 2, by + SW_BODY / 2,
                      BT_TUBE_BOT - 1, BT_BODY_TOP))
        # shoulder ring: switch body stops here; only the stem passes
        c = c.cut(cyl_z(bx, by, BT_BODY_TOP - 1, BT_BODY_TOP + BT_RING_T + 0.5,
                        5.2))
        # guide bore for the captive flange (above the shoulder ring)
        c = c.cut(cyl_z(bx, by, BT_BODY_TOP + BT_RING_T, CEIL + 0.01,
                        PL_GUIDE_D))
        # through-hole in the lid for the exposed shaft
        c = c.cut(cyl_z(bx, by, CEIL, OUT_H + 1, PL_HOLE_D))
        # 4 crush ribs = light press fit for any 6.0-6.2 mm switch body
        hi = SW_BODY / 2 - SW_RIB          # rib inner face
        lo = SW_BODY / 2 + 0.3             # rib root inside the wall
        rw = 0.7                           # rib half-width
        zr0, zr1 = BT_TUBE_BOT, BT_BODY_TOP - 0.3
        for (x0, x1, y0, y1) in [
                (bx + hi, bx + lo, by - rw, by + rw),
                (bx - lo, bx - hi, by - rw, by + rw),
                (bx - rw, bx + rw, by + hi, by + lo),
                (bx - rw, bx + rw, by - lo, by - hi)]:
            c = c.union(box(x0, x1, y0, y1, zr0, zr1))

    # ---- buzzer module pocket (slides in from below) --------------------
    bx0 = BUZ_XC - BUZ_L / 2 - BUZ_GAP / 2 - BUZ_WALL
    bx1 = BUZ_XC + BUZ_L / 2 + BUZ_GAP / 2 + BUZ_WALL
    by0 = BUZ_Y0 - BUZ_GAP / 2 - BUZ_WALL
    by1 = BUZ_Y0 + BUZ_W + BUZ_GAP / 2 + BUZ_WALL
    pz0 = CEIL - BUZ_POCKET_H
    c = c.union(box(bx0, bx1, by0, by1, pz0, CEIL))
    c = c.cut(box(bx0 + BUZ_WALL, bx1 - BUZ_WALL,
                  by0 + BUZ_WALL, by1 - BUZ_WALL,
                  pz0 - 1.0, CEIL))

    # speaker grille through the lid, over the buzzer can
    gx0 = BUZ_XC - (GRILLE_COLS - 1) * GRILLE_PITCH / 2
    gy0 = GRILLE_YC - (GRILLE_ROWS - 1) * GRILLE_PITCH / 2
    for i in range(GRILLE_COLS):
        for j in range(GRILLE_ROWS):
            c = c.cut(cyl_z(gx0 + i * GRILLE_PITCH, gy0 + j * GRILLE_PITCH,
                            CEIL - 0.01, OUT_H + 1, GRILLE_D))

    # ---- front face: visor + window -------------------------------------
    visor = (box(OLED_WIN_XC - VISOR_W/2, OLED_WIN_XC + VISOR_W/2,
                 -WALL - 1, -WALL + VISOR_D,
                 WIN_ZC - VISOR_H/2, WIN_ZC + VISOR_H/2).edges("|Y").fillet(VISOR_R))
    c = c.cut(visor)
    yv = -WALL + VISOR_D
    c = c.cut(frustum_y(yv - 0.01, yv + 1.2, OLED_WIN_XC, WIN_ZC,
                        WIN_W + 2.0, WIN_H + 2.0, WIN_W, WIN_H))

    # ---- USB-C opening (right wall): closed rounded slot ------------------
    uz0, uz1 = USB_CUT_ZC - USB_CUT_H / 2, USB_CUT_ZC + USB_CUT_H / 2
    c = c.cut(box(IN_W - 1, IN_W + WALL + 1, ESP_YC - USB_CUT_W / 2,
                  ESP_YC + USB_CUT_W / 2, uz0, uz1).edges("|X").fillet(1.5))
    # inner relief pocket: connector body and plug shoulder clearance
    m = USB_RELIEF_M
    relief = (box(IN_W - 0.1, IN_W + USB_RELIEF_D,
                  ESP_YC - USB_CUT_W / 2 - m, ESP_YC + USB_CUT_W / 2 + m,
                  max(0.0, uz0 - m), uz1 + m).edges("|X").fillet(2.0))
    c = c.cut(relief)

    # ---- heart on top marks the touch spot --------------------------------
    hp = heart_pts(16.0)
    ring = (cq.Workplane("XY").polyline(hp).close().extrude(0.5)
            .cut(cq.Workplane("XY").polyline(hp).close()
                 .offset2D(-1.1).extrude(0.5).translate((0, 0, -0.1))))
    c = c.cut(ring.translate((TT_XC, TT_YC, OUT_H - 0.35)))

    # ---- screw pilots ------------------------------------------------------
    for (bx, by) in BOSSES:
        c = c.cut(cyl_z(bx, by, BASE_T - 0.1, BASE_T + PILOT_DEPTH, PILOT_D))
    return c

# =====================================================================
# BASE - snap-in cradles (no glue, no tape)
# =====================================================================
CRADLE_GAP = 0.15       # pocket clearance around a PCB
FINGER_T = 1.0          # in-plane thickness of a spring finger
FINGER_SLOT = 0.9       # gap around the finger (both sides of the base plate)
HOOK_W = 1.4            # width of the hook along the board edge
HOOK_OVER = 0.45        # how far the hook overlaps the PCB top
HOOK_CLEAR = 0.10       # hook underside above the PCB top
HOOK_T = 0.6            # hook thickness (top of hook = board top + 0.7)


def snap_cradle(b, cx, cy, L, W, depth, board_t, fingers,
                finger_t=FINGER_T, slot=FINGER_SLOT):
    """Cut a locating pocket and add snap fingers around it.

    fingers: list of (side, hook_pos, length) with side in
      '-y' (front), '+y' (back), '-x' (left), '+x' (right).
    hook_pos is the hook centre measured along that edge (x for +-y,
    y for +-x).  length > 0 puts the anchor on the +tangent side of the
    hook, length < 0 on the -tangent side.  Each finger is a cantilever
    cut out of the base plate: press the PCB in, the 45 deg nose cams the
    finger outward, then it snaps back over the board.  Lift the board
    with a fingernail to remove it.

    finger_t / slot override the global finger dimensions; the long
    ESP32 board only has 2.5 mm to the left wall, so its finger is a
    little thinner and its clearance slot opens to the base edge.
    """
    x0, x1 = cx - L / 2 - CRADLE_GAP, cx + L / 2 + CRADLE_GAP
    y0, y1 = cy - W / 2 - CRADLE_GAP, cy + W / 2 + CRADLE_GAP
    cutters = [box(x0, x1, y0, y1, BASE_T - depth, BASE_T + 0.1)]
    adds = []

    board_top = BASE_T - depth + board_t
    hb = board_top + HOOK_CLEAR            # hook underside
    ht = hb + HOOK_T                       # hook top

    for (side, hp, length) in fingers:
        s = 1.0 if length > 0 else -1.0
        ln = abs(length)
        if side == '-y':
            ang, xc, perp = 0, hp - cx, W / 2
        elif side == '+y':
            ang, xc, perp = 180, cx - hp, W / 2
        elif side == '+x':
            ang, xc, perp = 90, hp - cy, L / 2
        elif side == '-x':
            ang, xc, perp = 270, cy - hp, L / 2
        else:
            raise ValueError(side)

        yw = -(perp + CRADLE_GAP)          # pocket wall in the local frame
        xf = xc - s * (0.2 + HOOK_W / 2)   # free end of the finger
        xa = xf + s * ln                   # anchored end
        xh0, xh1 = xc - HOOK_W / 2, xc + HOOK_W / 2

        # U-slot: outer side, inner side (under the PCB edge) and free end
        sl0, sl1 = min(xf - s * slot, xa), max(xf - s * slot, xa)
        fc = box(sl0, sl1, yw - finger_t - slot, yw - finger_t,
                 -0.1, BASE_T + 0.1)
        fc = fc.union(box(sl0, sl1, yw, yw + slot, -0.1, BASE_T + 0.1))
        e0, e1 = min(xf - s * slot, xf), max(xf - s * slot, xf)
        fc = fc.union(box(e0, e1, yw - finger_t, yw + slot,
                          -0.1, BASE_T + 0.1))

        # hook post on the finger + 45 deg lead-in nose over the PCB
        f = box(xh0, xh1, yw - finger_t, yw, BASE_T, ht)
        f = f.union(cq.Workplane("YZ", origin=(xh0, 0, 0))
                    .polyline([(yw, hb), (yw, ht),
                               (yw + CRADLE_GAP + HOOK_OVER, hb)])
                    .close().extrude(xh1 - xh0))

        if ang:
            f = f.rotate((0, 0, 0), (0, 0, 1), ang)
            fc = fc.rotate((0, 0, 0), (0, 0, 1), ang)
        adds.append(f.translate((cx, cy, 0)))
        cutters.append(fc.translate((cx, cy, 0)))

    for a in adds:
        b = b.union(a)
    for c in cutters:
        b = b.cut(c)
    return b


def make_base():
    b = rbox(FIT, IN_W - FIT, FIT, IN_D - FIT, 0, BASE_T, R_IN - FIT)

    # ESP32-C3 CORE: snap-in cradle, USB end open to the right edge -----------
    ex_cx = (ESP_X0 + ESP_X1) / 2
    b = snap_cradle(b, ex_cx, ESP_YC, ESP_L, ESP_W, ESP_RECESS, ESP_T,
                    [('-x', 12.0, +5.5),      # antenna end, front hook
                     ('-x', 25.0, -5.5)],     # antenna end, rear hook
                    finger_t=0.8, slot=1.6)   # slot opens to the left base edge
    # open the pocket to the right edge so the 0.5 mm wall gap is usable
    b = b.cut(box(ESP_X1, IN_W + 1, ESP_Y0 - 0.5, ESP_Y0 + ESP_W + 0.5,
                  BASE_T - ESP_RECESS, BASE_T + 0.1))

    # MPU6050: snap-in cradle BEHIND the long board (X arrow to the front) ----
    mpu_cy = MPU_Y0 + MPU_W / 2
    b = snap_cradle(b, MPU_XC, mpu_cy, MPU_L, MPU_W, MPU_DEPTH, 1.6,
                    [('+x', 36.0, +6.0),      # right edge
                     ('-x', 42.0, -6.0)])     # left edge

    # cooling vents in the strip between the OLED channel and the board
    for gx in (10.5, 15.3, 20.1, 24.9, 29.7, 34.5, 39.3, 44.1):
        b = b.cut(cyl_z(gx, 6.5, -0.1, BASE_T + 0.1, 2.6))

    # 4x M3 countersunk from below
    for (bx, by) in BOSSES:
        b = b.cut(cyl_z(bx, by, -0.1, BASE_T + 0.1, SCREW_D))
        b = b.cut(countersink(bx, by, 0.0, 1.6))
    return b

# =====================================================================
# PLUNGER (prints flange-down, no supports)
# =====================================================================
def make_plunger():
    flange = cyl_z(0, 0, 0, BT_FLANGE_T, PL_FLANGE_D)
    shaft = cyl_z(0, 0, BT_FLANGE_T, BT_FLANGE_T + BT_SHAFT_LEN, PL_SHAFT_D)
    p = flange.union(shaft)
    p = p.faces(">Z").edges().chamfer(0.5)
    return p

# =====================================================================
# MAIN
# =====================================================================
if __name__ == "__main__":
    import time
    t0 = time.time()

    cover = make_cover()
    base = make_base()
    plunger = make_plunger()

    parts = [("cover", cover), ("base", base), ("plunger", plunger)]
    for name, obj in parts:
        cq.exporters.export(obj, os.path.join(OUT, name + ".step"))
        cq.exporters.export(obj, os.path.join(OUT, name + ".stl"),
                            tolerance=0.03, angularTolerance=0.2)

    # cover as it prints: top face on the bed
    cover_print = cover.rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, OUT_H))
    cq.exporters.export(cover_print, os.path.join(OUT, "cover_print.stl"),
                        tolerance=0.03, angularTolerance=0.2)

    # two plungers on one plate
    two = plunger.union(plunger.translate((PL_FLANGE_D + 4.0, 0, 0)))
    cq.exporters.export(two, os.path.join(OUT, "buttons.stl"),
                        tolerance=0.03, angularTolerance=0.2)

    print("\n--- parts ---")
    for name, obj in parts:
        s = obj.val()
        bb = s.BoundingBox()
        print("%-8s valid=%-5s vol=%6.2f cm3  bbox=%.1f x %.1f x %.1f mm"
              % (name, s.isValid(), s.Volume() / 1000.0,
                 bb.xlen, bb.ylen, bb.zlen))
    print("\nwrote %s" % OUT)
    print("done in %.1f s" % (time.time() - t0))


