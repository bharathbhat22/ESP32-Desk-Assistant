"""Mirror the Arduino sketch to the delivery folder and rebuild COMPLETE_CODE.txt.

Run:  python sync_firmware.py

Source : C:\\Users\\bhatb\\OneDrive\\Documents\\Arduino\\sketch_nov26a
Delivery: C:\\Users\\bhatb\\Downloads\\cute_esp32_assistant_v4  (+ COMPLETE_CODE.txt)

The delivery copy renames the sketch to cute_esp32_assistant_v4.ino so the
folder name and the .ino name match, which the Arduino IDE requires when you
open the folder directly.  COMPLETE_CODE.txt is a plain concatenation of the
sketch and matrix_ui.h for pasting into a single-file editor.
"""
import os
import shutil

SKETCH_DIR = r"C:\Users\bhatb\OneDrive\Documents\Arduino\sketch_nov26a"
OUT_DIR = r"C:\Users\bhatb\Downloads\cute_esp32_assistant_v4"
COMPLETE = r"C:\Users\bhatb\Downloads\COMPLETE_CODE.txt"

INO_SRC = "sketch_nov26a.ino"
INO_DST = "cute_esp32_assistant_v4.ino"
HEADERS = ["matrix_ui.h"]


def main():
    os.makedirs(OUT_DIR, exist_ok=True)

    shutil.copyfile(os.path.join(SKETCH_DIR, INO_SRC),
                    os.path.join(OUT_DIR, INO_DST))
    print("copied", INO_DST)
    for h in HEADERS:
        shutil.copyfile(os.path.join(SKETCH_DIR, h), os.path.join(OUT_DIR, h))
        print("copied", h)

    parts = [(INO_SRC, os.path.join(SKETCH_DIR, INO_SRC))]
    parts += [(h, os.path.join(SKETCH_DIR, h)) for h in HEADERS]

    chunks = []
    for i, (name, path) in enumerate(parts, 1):
        with open(path, encoding="utf-8") as fh:
            body = fh.read().lstrip("\ufeff").rstrip("\n")
        chunks.append("// ===== FILE %d of %d: %s =====\n%s\n"
                      % (i, len(parts), name, body))

    with open(COMPLETE, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(chunks))

    size = os.path.getsize(COMPLETE)
    print("wrote", COMPLETE, "(%d bytes, %d files)" % (size, len(parts)))


if __name__ == "__main__":
    main()
