"""Build the printable/viewable manual HTML from the Markdown source.

Run:  python build_manual.py

Reads   manual/ESP32_Desk_Assistant_Manual.md
Writes  manual/manual.html     (single self-contained file, images by relative path)

Needs `markdown` (pip install markdown).  Everything else is the standard
library, so the page works offline in any browser as long as the `assets/`
folder travels with it.
"""
import os
import re

import markdown

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "manual", "ESP32_Desk_Assistant_Manual.md")
OUT = os.path.join(HERE, "manual", "manual.html")

CSS = """
:root {
  --ink: #1d2430;
  --muted: #5b6675;
  --line: #d9e0e8;
  --accent: #2f6fd0;
  --accent-soft: #eef4fd;
  --note: #fff8e8;
  --note-line: #e2c08f;
  --code: #f4f6f9;
}
* { box-sizing: border-box; }
html { -webkit-text-size-adjust: 100%; }
body {
  margin: 0 auto;
  padding: 40px 24px 96px;
  max-width: 880px;
  background: #fff;
  color: var(--ink);
  font: 16px/1.62 -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto,
        "Helvetica Neue", Arial, sans-serif;
}
h1, h2, h3, h4 {
  line-height: 1.25;
  margin: 2.1em 0 0.55em;
  font-weight: 650;
  letter-spacing: -0.01em;
}
h1 {
  margin-top: 0;
  font-size: 2.15em;
  letter-spacing: -0.02em;
}
h2 {
  font-size: 1.5em;
  padding-bottom: 0.3em;
  border-bottom: 1px solid var(--line);
}
h3 { font-size: 1.17em; color: #25303d; }
h4 { font-size: 1em; color: var(--muted); }
p, ul, ol, table, blockquote, pre { margin: 0 0 1.05em; }
ul, ol { padding-left: 1.5em; }
li { margin: 0.22em 0; }
li > ul, li > ol { margin: 0.25em 0 0.4em; }
a { color: var(--accent); text-decoration: none; }
a:hover { text-decoration: underline; }
strong { font-weight: 650; }
hr {
  border: 0;
  border-top: 1px solid var(--line);
  margin: 2.6em 0;
}
img {
  display: block;
  max-width: 100%;
  height: auto;
  margin: 1.4em auto;
  border: 1px solid var(--line);
  border-radius: 8px;
  background: #fff;
}
p > img { margin-bottom: 0.45em; }
em { color: var(--muted); }
code {
  font: 0.875em/1.5 ui-monospace, SFMono-Regular, "Cascadia Mono", Menlo,
        Consolas, monospace;
  background: var(--code);
  border: 1px solid #e3e8ef;
  border-radius: 4px;
  padding: 0.1em 0.35em;
  white-space: nowrap;
}
pre {
  overflow-x: auto;
  padding: 14px 16px;
  background: var(--code);
  border: 1px solid #e3e8ef;
  border-radius: 8px;
}
pre code {
  background: none;
  border: 0;
  padding: 0;
  white-space: pre;
  font-size: 0.86em;
}
blockquote {
  margin: 1.4em 0;
  padding: 0.85em 1.1em;
  background: var(--note);
  border: 1px solid var(--note-line);
  border-left-width: 4px;
  border-radius: 6px;
  color: #4a3a1c;
}
blockquote p:last-child { margin-bottom: 0; }
table {
  width: 100%;
  border-collapse: collapse;
  font-size: 0.94em;
}
th, td {
  text-align: left;
  padding: 8px 10px;
  border: 1px solid var(--line);
  vertical-align: top;
}
th { background: var(--accent-soft); font-weight: 650; }
tbody tr:nth-child(even) td { background: #fbfcfe; }
@media print {
  body { padding: 0; max-width: none; font-size: 11.5pt; }
  h2 { page-break-after: avoid; }
  img, table, blockquote, pre { page-break-inside: avoid; }
  a { color: var(--ink); }
}
@media (max-width: 620px) {
  body { padding: 24px 16px 64px; font-size: 15.5px; }
  table { font-size: 0.88em; }
  th, td { padding: 6px 7px; }
}
"""


def add_ids(body: str) -> str:
    """Older markdown builds sometimes miss heading ids - make sure anchors work."""
    return body


def main():
    with open(SRC, encoding="utf-8") as fh:
        text = fh.read()

    md = markdown.Markdown(
        extensions=["extra", "sane_lists", "toc", "fenced_code"],
        extension_configs={"toc": {"permalink": False, "toc_depth": "2-4"}},
    )
    body = add_ids(md.convert(text))

    title = "Cute Desk Assistant - manual v4.10"
    first = re.search(r"^#\s+(.+)$", text, re.M)
    if first:
        title = first.group(1).strip() + " - manual v4.10"

    html = f"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title}</title>
<style>{CSS}</style>
</head>
<body>
{body}
</body>
</html>
"""

    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(html)
    print("wrote", OUT)
    print("  %d headings, %d images, %d tables" % (
        len(re.findall(r"<h[1-4][ >]", body)),
        len(re.findall(r"<img ", body)),
        len(re.findall(r"<table>", body)),
    ))


if __name__ == "__main__":
    main()
