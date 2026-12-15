"""Render the assembled ESP32_Desk_Case_C3 for the manual.

Uses the real CadQuery model and the depth-buffer renderer from the
case folder.  Run:  python case_iso.py  ->  manual/assets/case_iso.png
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
CASE = r"C:\Users\bhatb\Downloads\ESP32_Desk_Case_C3"
sys.path.insert(0, CASE)

import turntable as tt


def main():
    parts, scope = tt.build_meshes()
    img = tt.render_image(parts, scope, 24, -72, 1376, 1216, supersample=2)
    path = os.path.join(HERE, "manual", "assets", "case_iso.png")
    Image.fromarray(img).save(path)
    print("wrote", path)


if __name__ == "__main__":
    main()
