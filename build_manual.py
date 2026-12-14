"""Build the self-contained illustrated manual (HTML) from the Markdown source.

Images are inlined as data URIs so manual.html is a single portable file.
Run:  python build_manual.py
"""
import base64
import os
import re

import markdown

HERE = os.path.dirname(os.path.abspath(__file__))
MANUAL = os.path.join(HERE, "manual")
SRC = os.path.join(MANUAL, "ESP32_Desk_Assistant_Manual.md")
OUT = os.path.join(MANUAL, "manual.html")

MIME = {
    ".png": "image/png",
    ".jpg": "image/jpeg",
    ".jpeg": "image/jpeg",
    ".gif": "image/gif",
    ".webp": "image/webp",
}


def data_uri(path):
    ext = os.path.splitext(path)[1].lower()
    with open(path, "rb") as fh:
        blob = base64.b64encode(fh.read()).decode("ascii")
    return "data:%s;base64,%s" % (MIME.get(ext, "application/octet-stream"), blob)


CSS = """
:root{
  --paper:#f7f5f0; --ink:#1d2320; --muted:#5d665f; --line:#ddd8cd;
  --green:#1f6f4a; --green-soft:#e3efe7; --dark:#141a17; --amber:#b4741c;
  --card:#fffdf8;
}
*{box-sizing:border-box}
html{scroll-behavior:smooth}
body{
  margin:0; background:var(--paper); color:var(--ink);
  font:16px/1.62 "Segoe UI",system-ui,-apple-system,"Helvetica Neue",Arial,sans-serif;
  -webkit-font-smoothing:antialiased;
}
.wrap{display:grid;grid-template-columns:270px minmax(0,1fr);gap:0;max-width:1280px;margin:0 auto}
/* ---------- cover ---------- */
header.cover{
  grid-column:1/-1; background:
    radial-gradient(1100px 420px at 78% -10%, #2c5e46 0%, transparent 60%),
    radial-gradient(700px 300px at 12% 120%, #27423a 0%, transparent 55%),
    var(--dark);
  color:#eef3ee; padding:54px 44px 46px; position:relative; overflow:hidden;
}
header.cover:after{
  content:""; position:absolute; inset:auto -80px -140px auto; width:420px; height:420px;
  border-radius:50%; border:1px solid rgba(255,255,255,.09);
}
.kicker{font-size:12px;letter-spacing:.22em;text-transform:uppercase;color:#8fd0ad;font-weight:700}
header.cover h1{font-size:clamp(34px,5vw,56px);line-height:1.03;margin:14px 0 10px;letter-spacing:-.02em;font-weight:800}
header.cover .sub{font-size:clamp(16px,2vw,20px);color:#b9c8be;max-width:44ch;margin:0}
.badges{display:flex;flex-wrap:wrap;gap:8px;margin-top:26px}
.badge{font-size:12px;padding:6px 11px;border-radius:999px;border:1px solid rgba(255,255,255,.22);
  color:#dce9e0;background:rgba(255,255,255,.05);letter-spacing:.03em}
.badge b{color:#fff}
.cover-note{margin-top:26px;font-size:12.5px;color:#93a79b;max-width:70ch}
.cover-note b{color:#cfe2d6}
/* ---------- sidebar ---------- */
nav.toc{
  position:sticky;top:0;align-self:start;max-height:100vh;overflow:auto;
  padding:26px 18px 40px 26px;border-right:1px solid var(--line);
  background:#f1eee6;
}
nav.toc .toc-title{font-size:11px;letter-spacing:.18em;text-transform:uppercase;color:var(--muted);font-weight:700;margin:0 0 12px}
nav.toc ol{list-style:none;margin:0;padding:0;counter-reset:toc}
nav.toc li{counter-increment:toc;margin:0}
nav.toc a{
  display:flex;gap:9px;align-items:baseline;text-decoration:none;color:#39423b;
  padding:6px 8px;border-radius:7px;font-size:13.5px;line-height:1.3;
}
nav.toc a:before{content:counter(toc,decimal-leading-zero);font-size:10.5px;color:#9aa39a;font-variant-numeric:tabular-nums;min-width:18px}
nav.toc a:hover{background:#e6e2d6;color:#121814}
.toc-actions{margin-top:18px;display:flex;flex-direction:column;gap:8px}
.toc-actions button{
  font:inherit;font-size:12.5px;font-weight:600;cursor:pointer;border-radius:8px;padding:8px 10px;
  border:1px solid #cfc9bb;background:#fffdf8;color:#2b332d;
}
.toc-actions button:hover{background:#e9f1ea;border-color:#b9cdbd}
/* ---------- body ---------- */
main{padding:34px 46px 90px;min-width:0;background:var(--paper)}
main>h2{
  font-size:30px;line-height:1.15;margin:58px 0 14px;letter-spacing:-.015em;scroll-margin-top:24px;
  padding-top:22px;border-top:1px solid var(--line);position:relative;
}
main>h2:first-child{margin-top:6px;border-top:0;padding-top:0}
main>h2:before{
  content:"";position:absolute;left:-46px;top:26px;width:28px;height:3px;background:var(--green);border-radius:2px;
}
main>h2:first-child:before{top:10px}
h3{font-size:20px;margin:34px 0 8px;scroll-margin-top:20px}
h4{font-size:16px;margin:24px 0 6px;color:#2f3a32}
p{margin:10px 0}
a{color:var(--green);text-underline-offset:2px}
strong{color:#111713}
ul,ol{padding-left:24px}
li{margin:5px 0}
hr{border:0;border-top:1px solid var(--line);margin:40px 0}
blockquote{
  margin:16px 0;padding:12px 16px;border-left:3px solid var(--amber);
  background:#fbf4e6;border-radius:0 8px 8px 0;color:#4a4232;
}
blockquote p{margin:4px 0}
code{font:.88em/1.4 "Cascadia Code",Consolas,"SF Mono",monospace;background:#eae6db;padding:2px 5px;border-radius:4px}
pre{
  background:#171d19;color:#dfe9e1;padding:16px 18px;border-radius:10px;overflow:auto;
  font:.86em/1.55 "Cascadia Code",Consolas,monospace;border:1px solid #232c26;
}
pre code{background:none;padding:0;color:inherit;font-size:1em}
/* ---------- tables ---------- */
.table-wrap{overflow-x:auto;margin:16px 0;border:1px solid var(--line);border-radius:10px;background:var(--card)}
table{border-collapse:collapse;width:100%;font-size:14px;min-width:420px}
th,td{padding:9px 12px;text-align:left;vertical-align:top;border-bottom:1px solid #e8e3d8}
th{background:var(--green-soft);color:#173c2a;font-size:12px;letter-spacing:.06em;text-transform:uppercase;font-weight:700;white-space:nowrap}
tr:last-child td{border-bottom:0}
tbody tr:nth-child(even){background:#fbf9f3}
td code{white-space:nowrap}
/* ---------- figures ---------- */
figure{
  margin:22px 0;background:var(--card);border:1px solid var(--line);border-radius:12px;
  padding:12px 12px 0;box-shadow:0 1px 0 rgba(0,0,0,.03),0 14px 30px -22px rgba(20,40,30,.35);
  break-inside:avoid;
}
figure img{display:block;width:100%;height:auto;border-radius:8px;background:#0d100e}
figure.small img{max-width:520px;margin:0 auto}
figcaption{font-size:12.5px;color:var(--muted);padding:10px 4px 12px;line-height:1.45}
figcaption:before{content:"▲ ";color:var(--green);font-size:9px;vertical-align:2px}
/* ---------- misc ---------- */
.lede{font-size:18px;color:#39433b}
li.task{list-style:none;margin-left:-18px}
li.task:before{content:"☐";color:var(--green);margin-right:8px}
footer.colophon{
  grid-column:1/-1;background:var(--dark);color:#93a79b;padding:30px 44px;font-size:13px;
  display:flex;flex-wrap:wrap;gap:10px 28px;align-items:center;justify-content:space-between;
}
footer.colophon b{color:#d7e6dc}
@media (max-width:800px){
  .wrap{grid-template-columns:1fr}
  nav.toc{position:static;max-height:none;border-right:0;border-bottom:1px solid var(--line);padding:20px 22px}
  nav.toc ol{columns:2;column-gap:18px}
  main{padding:26px 22px 70px}
  main>h2:before{display:none}
  header.cover{padding:38px 24px 34px}
}
@media (max-width:560px){
  nav.toc ol{columns:1}
  body{font-size:15px}
}
@media print{
  body{background:#fff;font-size:10.5pt}
  .wrap{display:block;max-width:none}
  nav.toc,.toc-actions,footer.colophon{display:none}
  header.cover{background:#fff;color:#111;padding:0 0 18px;border-bottom:2px solid #111}
  header.cover .kicker{color:#1f6f4a}
  header.cover .sub,header.cover .cover-note{color:#444}
  .badges{display:none}
  main{padding:0}
  main>h2{page-break-after:avoid;border-top:0;padding-top:0}
  main>h2:before{display:none}
  figure,table,pre,blockquote{page-break-inside:avoid}
  figure{box-shadow:none;border-color:#bbb}
  a{color:#111;text-decoration:none}
  .table-wrap{overflow:visible}
}
"""

JS = """
document.getElementById('printBtn')?.addEventListener('click',()=>window.print());
document.getElementById('topBtn')?.addEventListener('click',()=>window.scrollTo({top:0,behavior:'smooth'}));
"""


def inline_images(html, base):
    def repl(m):
        src = m.group(1)
        path = os.path.join(base, src.replace("/", os.sep))
        if not os.path.exists(path):
            raise SystemExit("missing image: " + path)
        return 'src="%s"' % data_uri(path)

    return re.sub(r'src="([^"]+)"', repl, html)


def figures(html):
    # A paragraph that contains only one image becomes a captioned figure.
    def repl(m):
        alt, attrs = m.group(1), m.group(2)
        cls = ' class="small"' if "pinout" in attrs or "button" in attrs else ""
        return ('<figure%s><img alt="%s" %s><figcaption>%s</figcaption></figure>'
                % (cls, alt, attrs, alt))

    return re.sub(r'<p><img alt="([^"]*)" (src="[^"]+"\s*/?)></p>', repl, html)


def wrap_tables(html):
    return re.sub(r"<table>", '<div class="table-wrap"><table>', html).replace(
        "</table>", "</table></div>")


def add_checklist_class(html):
    # The "Before you power on" list is a Markdown task-style list of `- [ ]`.
    return html.replace("<li>[ ] ", '<li class="task">')


def build():
    with open(SRC, "r", encoding="utf-8") as fh:
        src = fh.read()

    md = markdown.Markdown(extensions=["tables", "fenced_code", "toc", "sane_lists"],
                           extension_configs={"toc": {"permalink": False}})
    body = md.convert(src)
    # The cover already carries the title and subtitle.
    body = re.sub(r'<h1[^>]*>.*?</h1>\s*<h3[^>]*>Build, wiring.*?</h3>', '', body, count=1, flags=re.S)
    # The HTML has its own sticky sidebar; drop the duplicate in-page list.
    body = re.sub(r'<h2 id="contents">Contents</h2>\s*<ol>.*?</ol>', '', body, flags=re.S)
    body = re.sub(r'<hr\s*/?>', '', body)
    body = figures(body)
    body = wrap_tables(body)
    body = add_checklist_class(body)
    body = inline_images(body, MANUAL)

    # Build sidebar from the h2 headings in order.
    heads = re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', body)
    toc = "\n".join('<li><a href="#%s">%s</a></li>' % (hid, re.sub(r"<[^>]+>", "", txt))
                    for hid, txt in heads)

    html = f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cute Desk Assistant — Build &amp; User Manual</title>
<style>{CSS}</style>
</head>
<body>
<div class="wrap">
<header class="cover">
  <div class="kicker">Build &amp; user manual · firmware v4.5</div>
  <h1>Cute Desk<br>Assistant</h1>
  <p class="sub">A palm-sized OLED companion with a face that follows your hand —
  plus a clock, alarms, focus timer, weather, drawing canvas and a one-button game.</p>
  <div class="badges">
    <span class="badge"><b>ESP32-C3</b> SuperMini</span>
    <span class="badge"><b>128×64</b> I²C OLED</span>
    <span class="badge"><b>14</b> screens</span>
    <span class="badge"><b>B1-only</b> fallback</span>
    <span class="badge"><b>OTA</b> + web studio</span>
  </div>
  <p class="cover-note"><b>About the pictures:</b> every screen image is drawn at the real
  128×64 resolution with the device's 5×7 font. The wiring cards and pinout are drawn to
  the firmware’s pin map, and the case views come from the ESP32_Desk_Case_C3 model.
  The face demo is an animated GIF — open this file in a browser to see it move.</p>
</header>
<nav class="toc" aria-label="Contents">
  <p class="toc-title">Contents</p>
  <ol>{toc}</ol>
  <div class="toc-actions">
    <button id="topBtn" type="button">↑ Back to top</button>
    <button id="printBtn" type="button">Print / save as PDF</button>
  </div>
</nav>
<main>
{body}
</main>
<footer class="colophon">
  <span><b>Cute Desk Assistant</b> — build &amp; user manual, v4.5</span>
  <span>14 pages · 3 alarms · 4 canvas slots · 4 saved networks · OTA</span>
  <span>Keep the antenna clear.</span>
</footer>
</div>
<script>{JS}</script>
</body>
</html>
"""
    with open(OUT, "w", encoding="utf-8") as fh:
        fh.write(html)
    print("wrote", OUT, round(len(html) / 1024 / 1024, 2), "MB")


if __name__ == "__main__":
    build()
