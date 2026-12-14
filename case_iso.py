"""Render the assembled ESP32_Desk_Case_C3 case for the manual.

Uses the real CadQuery model and dimensions from the case project, culls
back faces and merges every part into one collection so the painter's
sorting holds up. Writes manual/assets/case_iso.png.

Needs cadquery and the case folder in Downloads:
  python -m pip install cadquery
"""
import os
import sys

import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection

CASE_DIR = os.path.join(os.path.expanduser("~"), "Downloads", "ESP32_Desk_Case_C3")
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "manual", "assets")

ELEV, AZIM = 25.0, -108.0
LIGHT = np.array([0.45, -0.55, 0.70])


def render(out_path=None):
    sys.path.insert(0, CASE_DIR)
    import cadquery as cq
    import esp32_desk_case_c3 as m

    e, a = np.radians(ELEV), np.radians(AZIM)
    cam = np.array([np.cos(e) * np.cos(a), np.cos(e) * np.sin(a), np.sin(e)])
    light = LIGHT / np.linalg.norm(LIGHT)

    polys_all, rgb_all = [], []

    def add(shape, color, tol=0.16):
        v, t = shape.val().tessellate(tol, 0.2)
        verts = np.array([[p.x, p.y, p.z] for p in v])
        polys = verts[np.array(t)]
        n = np.cross(polys[:, 1] - polys[:, 0], polys[:, 2] - polys[:, 0])
        n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-12
        keep = n @ cam > 0.02
        polys, n = polys[keep], n[keep]
        inten = 0.46 + 0.54 * np.clip(n @ light, 0, 1)
        base = np.array(matplotlib.colors.to_rgb(color))
        polys_all.append(polys)
        rgb_all.append(base[None, :] * inten[:, None])

    def box(x0, x1, y0, y1, z0, z1):
        return (cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False)
                .translate((x0, y0, z0)))

    add(m.make_cover(), "#d7e0e5")
    add(m.make_base(), "#ead0a6")

    # Dark planes the camera sees through the openings: the OLED bezel and
    # a USB-C shell in the wall slot.
    add(box(m.OLED_WIN_XC - m.OLED_W / 2, m.OLED_WIN_XC + m.OLED_W / 2,
            0.48, 3.00, m.WIN_ZC - 10.0, m.WIN_ZC + 10.0), "#0d1016")
    add(box(m.IN_W - 0.6, m.IN_W + 0.2, m.ESP_YC - 6.0, m.ESP_YC + 6.0,
            1.0, 8.2), "#2a2f36")

    # Caps as installed: flange on the lid, shaft down through the bore.
    plunger = m.make_plunger().rotate((0, 0, 0), (1, 0, 0), 180)
    for bx, by in m.BUTTONS:
        add(plunger.translate((bx, by, m.OUT_H + m.PL_FLANGE_T)), "#e08a6a")

    polys = np.concatenate(polys_all)
    rgb = np.concatenate(rgb_all)
    rgba = np.column_stack([rgb, np.ones(len(rgb))])

    fig = plt.figure(figsize=(9, 8), dpi=160)
    ax = fig.add_subplot(111, projection="3d")
    ax.add_collection3d(Poly3DCollection(polys, facecolors=rgba,
                                         edgecolor="none", zsort="average"))
    ax.set_box_aspect((m.IN_W, m.IN_D, m.OUT_H))
    ax.set_xlim(-3, m.IN_W + 3)
    ax.set_ylim(-3, m.IN_D + 3)
    ax.set_zlim(0, m.OUT_H + 2)
    ax.view_init(elev=ELEV, azim=AZIM)
    ax.set_axis_off()
    fig.tight_layout()

    out_path = out_path or os.path.join(OUT, "case_iso.png")
    fig.savefig(out_path, bbox_inches="tight", facecolor="white")
    plt.close(fig)
    print("wrote", out_path)
    return out_path


if __name__ == "__main__":
    render()
