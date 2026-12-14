"""
PEM15 case - 3D layout render for the ESP32-C3 desk assistant.

Coordinates in millimetres from the inside bottom-left corner.
x = length (0..127), y = width (0..83), z = height (0..35).
"""

import matplotlib
matplotlib.use("Agg")

import matplotlib.pyplot as plt
import numpy as np
from matplotlib.colors import to_rgb
from matplotlib.patches import Rectangle, FancyArrowPatch, Circle
from mpl_toolkits.mplot3d.art3d import Poly3DCollection

W, D, H = 127.0, 83.0, 35.0

# name, x, y, w, d, h, colour, label, sub-label
FLOOR = [
    ("18650 holder",  4.0, 58.0, 78.0, 21.0, 16.0, "#475569", "18650 HOLDER", "78 × 21"),
    ("Buzzer",       88.0, 60.0, 34.0, 13.0, 11.5, "#ea580c", "BUZZER",       "34 × 13"),
    ("TP4056",        4.0, 32.0, 26.0, 19.0,  5.0, "#16a34a", "TP4056",       "26 × 19"),
    ("MT3608",       34.0, 33.0, 36.0, 17.0, 12.0, "#2563eb", "MT3608",       "36 × 17"),
    ("NRF24L01 PA",  70.0, 31.0, 45.0, 20.0,  7.0, "#0d9488", "NRF24 PA/LNA", "45 × 20"),
    ("ESP32-C3",      8.0,  6.0, 22.0, 18.0,  4.0, "#7c3aed", "ESP32-C3",     "22 × 18"),
    ("MPU6050",      38.0,  6.0, 21.0, 16.0,  3.0, "#d97706", "MPU6050",      "21 × 16"),
    ("Slide switch",117.0,  6.0,  9.0, 12.0,  7.0, "#dc2626", "",             ""),
]
LID = [
    ("OLED 0.96", 45.0, 28.0, 27.0, 27.0, 4.0, "#1f2937", "OLED", "27 × 27"),
    ("Button 1",  75.0, 37.0, 6.0, 6.0, 6.0,  "#db2777", "B1", ""),
    ("Button 2",  93.0, 37.0, 6.0, 6.0, 6.0,  "#db2777", "B2", ""),
    ("Touch TTP223", 81.5, 8.5, 11.0, 15.0, 1.6, "#38bdf8", "", ""),
]

SHADE = {0: 0.60, 1: 1.00, 2: 0.86, 3: 0.76, 4: 0.84, 5: 0.72}
TAG = dict(boxstyle="round,pad=0.22", fc="white", ec="none", alpha=0.82)


def faces(x, y, z, dx, dy, dz):
    x0, x1, y0, y1, z0, z1 = x, x + dx, y, y + dy, z, z + dz
    return [
        [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)],
        [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)],
        [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)],
        [(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)],
        [(x0, y0, z0), (x0, y1, z0), (x0, y1, z1), (x0, y0, z1)],
        [(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)],
    ]


def box3d(ax, x, y, z, dx, dy, dz, color, alpha=1.0, shade=True,
          edge="#1e293b", lw=0.7, label=None, fs=7.0):
    base = np.array(to_rgb(color))
    cols = [np.clip(base * SHADE[i], 0, 1) if shade else base for i in range(6)]
    ax.add_collection3d(Poly3DCollection(
        faces(x, y, z, dx, dy, dz), facecolors=cols,
        edgecolors=edge, linewidths=lw, alpha=alpha))
    if label:
        ax.text(x + dx / 2, y + dy / 2, z + dz + 2.9, label,
                ha="center", va="center", fontsize=fs, color="#0f172a",
                fontweight="bold", zorder=60, clip_on=False, bbox=TAG)


def cutaway(ax, lid_z=None):
    # NOTE: mplot3d sorts whole collections by average depth, so an opaque
    # floor would hide the low boards - keep these fills very light.
    box3d(ax, -2, -2, -2, W + 4, D + 4, 2, "#e2e8f0", alpha=0.10,
          shade=False, edge="#94a3b8", lw=0.8)
    for (x, y, dx, dy) in [(0, D, W, 2), (-2, 0, 2, D)]:      # far walls
        box3d(ax, x, y, 0, dx, dy, H, "#e2e8f0", alpha=0.12,
              shade=False, edge="#94a3b8", lw=0.7)

    for xs, ys in [([0, W], [0, 0]), ([W, W], [0, D])]:       # near walls
        ax.plot(xs, ys, [H, H], color="#94a3b8", lw=1.0, ls=(0, (4, 4)))
    for (cx, cy) in [(0, 0), (W, 0), (W, D), (0, D)]:
        ax.plot([cx, cx], [cy, cy], [0, H], color="#cbd5e1", lw=0.8)

    if lid_z is not None:
        box3d(ax, -2, -2, lid_z, W + 4, D + 4, 2.5, "#e2e8f0",
              alpha=0.12, shade=False, edge="#475569", lw=1.1)
        for (cx, cy) in [(0, 0), (W, 0), (W, D), (0, D)]:
            ax.plot([cx, cx], [cy, cy], [H, lid_z],
                    color="#94a3b8", lw=0.8, ls=(0, (2, 4)))


def setup3d(ax, elev, azim, zmax):
    ax.set_box_aspect((W + 8, D + 8, zmax + 6), zoom=1.26)
    ax.view_init(elev=elev, azim=azim)
    ax.set_xlim(-4, W + 4)
    ax.set_ylim(-4, D + 4)
    ax.set_zlim(-2, zmax)
    ax.set_axis_off()
    ax.set_proj_type("persp", focal_length=1.1)


# ============================================================== figure
fig = plt.figure(figsize=(18, 12.0), facecolor="white")
gs = fig.add_gridspec(2, 2, height_ratios=[1.22, 1.0],
                      left=0.015, right=0.985, top=0.898, bottom=0.028,
                      wspace=0.02, hspace=0.06)

fig.suptitle("PEM15  ·  ESP32-C3 desk assistant  ·  case layout",
             fontsize=22, fontweight="bold", color="#0f172a", y=0.970)
fig.text(0.5, 0.932,
         "Interior 127 × 83 × 35 mm   ·   every part drawn at its real footprint "
         "(all dimensions in mm)",
         ha="center", fontsize=11.5, color="#64748b")

# ------------------------------------------------- 1. 3D, lid off
ax1 = fig.add_subplot(gs[0, 0], projection="3d")
setup3d(ax1, 34, -60, H)
cutaway(ax1)
for name, x, y, w, d, h, c, lab, sub in FLOOR:
    box3d(ax1, x, y, 0, w, d, h, c, label=lab, fs=6.6)
ax1.set_title("Lid off", fontsize=13.5, color="#334155", pad=-6)

# ------------------------------------------------- 2. 3D, lid lifted
ax2 = fig.add_subplot(gs[0, 1], projection="3d")
LID_Z = H + 26
setup3d(ax2, 30, -54, LID_Z + 8)
cutaway(ax2, lid_z=LID_Z)
for name, x, y, w, d, h, c, lab, sub in FLOOR:
    box3d(ax2, x, y, 0, w, d, h, c)
for name, x, y, w, d, h, c, lab, sub in LID:
    box3d(ax2, x, y, LID_Z - h, w, d, h, c, label=lab, fs=6.4)
ax2.set_title("Lid lifted  —  OLED + buttons mount on the lid",
              fontsize=13.5, color="#334155", pad=-6)

CAPTION = ("front edge (bottom): USB-C 9 × 4    ·    left edge: charge port 10 × 4"
           "    ·    right edge: antenna ø 6.5, switch slot 3 × 8")


def plan_frame(ax, title, faint_boards=False, note=None):
    ax.set_xlim(-14, W + 14)
    ax.set_ylim(-22, D + 8)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.add_patch(Rectangle((0, 0), W, D, fc="#f8fafc", ec="#0f172a", lw=2.0,
                           zorder=1))
    for gx in range(10, int(W), 10):
        ax.plot([gx, gx], [0, D], color="#eef2f7", lw=0.7, zorder=0)
    for gy in range(10, int(D), 10):
        ax.plot([0, W], [gy, gy], color="#eef2f7", lw=0.7, zorder=0)

    if faint_boards:
        for name, x, y, w, d, h, c, lab, sub in FLOOR:
            ax.add_patch(Rectangle((x, y), w, d, fc="none", ec="#dbe3ec",
                                   lw=0.7, ls=(0, (1, 3)), zorder=2))

    # wall openings, drawn as ticks on the case edge
    ax.plot([14.5, 23.5], [0, 0], color="#0369a1", lw=3.0, zorder=6,
            solid_capstyle="butt")
    ax.plot([0, 0], [39.5, 43.5], color="#0369a1", lw=3.0, zorder=6,
            solid_capstyle="butt")
    ax.plot([W, W], [38, 44], color="#0d9488", lw=3.0, zorder=6,
            solid_capstyle="butt")
    ax.plot([W, W], [6, 12], color="#be123c", lw=3.0, zorder=6,
            solid_capstyle="butt")

    # dimensions
    ax.add_patch(FancyArrowPatch((0, -7.5), (W, -7.5), arrowstyle="<->",
                                 mutation_scale=11, lw=1.0, color="#334155"))
    ax.text(W / 2, -5.2, "127", ha="center", fontsize=9, color="#334155")
    ax.add_patch(FancyArrowPatch((-8.5, 0), (-8.5, D), arrowstyle="<->",
                                 mutation_scale=11, lw=1.0, color="#334155"))
    ax.text(-11.5, D / 2, "83", ha="center", va="center", rotation=90,
            fontsize=9, color="#334155")

    ax.text(W / 2, -15.5, CAPTION, ha="center", fontsize=7.4, color="#64748b")
    if note:
        ax.text(W / 2, -19.4, note, ha="center", fontsize=7.4, color="#0369a1")
    ax.set_title(title, fontsize=13.5, color="#334155", pad=8)


# ------------------------------------------------- 3. floor plan
ax3 = fig.add_subplot(gs[1, 0])
plan_frame(ax3, "Floor plan  —  where each board sits")
for name, x, y, w, d, h, c, lab, sub in FLOOR:
    ax3.add_patch(Rectangle((x, y), w, d, fc=c, ec="#0f172a", lw=1.0,
                            alpha=0.94, zorder=3))
    if lab:
        big = w * d > 600
        ax3.text(x + w / 2, y + d / 2 + (1.7 if big else 1.2), lab,
                 ha="center", va="center", fontsize=9.2 if big else 7.4,
                 color="white", fontweight="bold", zorder=4)
        ax3.text(x + w / 2, y + d / 2 - (2.7 if big else 2.2), sub,
                 ha="center", va="center", fontsize=6.6 if big else 5.8,
                 color="white", alpha=0.9, zorder=4)

ax3.annotate("switch", xy=(121.5, 12), xytext=(104, 21.0),
             fontsize=7.2, color="#b91c1c", fontweight="bold",
             arrowprops=dict(arrowstyle="-", lw=0.9, color="#b91c1c"))

# ------------------------------------------------- 4. lid plan
ax4 = fig.add_subplot(gs[1, 1])
plan_frame(ax4, "Lid plan  —  holes to cut", faint_boards=True,
           note="Touch: TTP223 taped to the lid underside at (87, 16) — "
                "no hole, keep 10 mm clear of the OLED and the battery")

# touch zone (no cut-out - the module sits under the lid)
ax4.add_patch(Rectangle((72.0, 6.0), 30.0, 20.0, fc="#e0f2fe", ec="#0369a1",
                        lw=1.3, ls=(0, (5, 3)), alpha=0.85, zorder=4))
ax4.add_patch(Rectangle((81.5, 8.5), 11.0, 15.0, fc="#7dd3fc", ec="#0369a1",
                        lw=1.1, alpha=0.9, zorder=5))
ax4.text(87.0, 24.0, "TOUCH ZONE", ha="center", va="center", fontsize=8.0,
         color="#075985", fontweight="bold", zorder=6)
ax4.text(87.0, 17.2, "TTP223", ha="center", va="center", fontsize=6.2,
         color="#0c4a6e", fontweight="bold", rotation=90, zorder=6)

cut = "#be123c"
ax4.add_patch(Rectangle((47.0, 35.25), 23.0, 12.5, fc="#0f172a",
                        ec=cut, lw=1.6, zorder=5))
ax4.text(58.5, 41.5, "OLED", ha="center", va="center", color="white",
         fontsize=7.0, fontweight="bold", zorder=6)
ax4.annotate("23 × 12.5", xy=(70.2, 41.5), xytext=(83, 47),
             fontsize=7.2, color=cut,
             arrowprops=dict(arrowstyle="-", lw=0.9, color=cut))

for cx, cy, txt in [(78, 40, "B1"), (96, 40, "B2")]:
    ax4.add_patch(Circle((cx, cy), 3.1, fc="white", ec=cut, lw=1.6, zorder=5))
    ax4.text(cx, cy, txt, ha="center", va="center", fontsize=6.4,
             color=cut, fontweight="bold", zorder=6)
ax4.annotate("2 × ø 6.2", xy=(96, 43.2), xytext=(96, 51), fontsize=7.2,
             color=cut, ha="center",
             arrowprops=dict(arrowstyle="-", lw=0.9, color=cut))

ax4.add_patch(Circle((105, 66.5), 3.2, fc="white", ec=cut, lw=1.6, zorder=5))
for ang in (45, 135, 225, 315):
    ax4.add_patch(Circle((105 + 5.2 * np.cos(np.radians(ang)),
                          66.5 + 5.2 * np.sin(np.radians(ang))),
                         0.85, fc="none", ec=cut, lw=1.1, zorder=5))
ax4.annotate("grille ø 6 + 4 × ø 1.5", xy=(105, 72.2), xytext=(76, 78),
             fontsize=7.2, color=cut, ha="center",
             arrowprops=dict(arrowstyle="-", lw=0.9, color=cut))

out = r"C:\Users\bhatb\OneDrive\Documents\Default Project\pem15_c3_layout.png"
fig.savefig(out, dpi=140, facecolor="white")
print("saved", out)
