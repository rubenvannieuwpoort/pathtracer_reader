#!/usr/bin/env python3
"""Turns src/*.md into the HTML reader. Needs pandoc, and ImageMagick for pictures.
With --pdf, also makes light-simulated.pdf. That needs Chrome or Chromium, and pdftotext.

Directives, each on a line of its own:
  {{code FILE#NAME}}             the part of FILE between "//: begin NAME" and "//: end NAME"
  {{listing FILE}}               all of FILE, folded away
  {{fig IMG | caption}}          a render from code/out
  {{compare A | B | label A | label B | caption}}   with a slider between them
  {{plot NAME | caption}}        a chart from figures.py
  {{diagram NAME | caption}}     a drawing from figures.py
"""
import html, pathlib, re, shutil, subprocess, sys, tempfile
import figures

HERE = pathlib.Path(__file__).parent
CODE = HERE.parent / "code"
PARTS = {"01": "Foundations", "06": "Less noise, better surfaces", "10": "Richer worlds", "14": "Further", "A": "Appendices"}
(HERE / "img").mkdir(exist_ok=True)

def image(name):
    src, dst = CODE / "out" / name, HERE / "img" / (pathlib.Path(name).stem + ".webp")
    if not src.exists():
        if dst.exists(): return "img/" + dst.name, size(dst)
        sys.exit(f"missing {src}: run `make all` in code/ first")
    if not dst.exists() or dst.stat().st_mtime < src.stat().st_mtime:
        subprocess.run(["magick", src, "-quality", "92", "-define", "webp:method=6", dst], check=True)
    return "img/" + dst.name, size(dst)

def size(path):
    return subprocess.run(["magick", "identify", "-format", "%w %h", path], capture_output=True, text=True, check=True).stdout.split()

def alt(caption):
    return html.escape(re.sub(r"[*`$\\]|\]\([^)]*\)|\[", "", caption), quote=True)

def snippet(ref):
    file, name = ref.split("#")
    lines, keep = (CODE / file).read_text().split("\n"), None
    for l in lines:
        s = l.strip()
        if s == f"//: begin {name}": keep = []
        elif s == f"//: end {name}":
            pad = min(len(x) - len(x.lstrip()) for x in keep if x.strip())
            return f'<p class="file">{file}</p>\n\n~~~~ cpp\n' + "\n".join(x[pad:] for x in keep) + "\n~~~~\n"
        elif keep is not None and not s.startswith("//: "): keep.append(l)
    sys.exit(f"no snippet {ref}")

def directive(m):
    kind, rest = m.group(1), m.group(2).strip()
    a = [x.strip() for x in rest.split(" | ")]
    cap = lambda t: f"\n<figcaption>\n\n{t}\n\n</figcaption>\n</figure>\n"
    if kind == "code": return snippet(rest)
    if kind == "listing":
        text = "\n".join(l for l in (CODE / rest).read_text().rstrip("\n").split("\n") if not l.strip().startswith("//: "))
        lang = "makefile" if rest == "Makefile" else "cpp"
        return f'<details id="{rest.replace("/", "-").replace(".", "-")}"><summary><code>{rest}</code> <small>{text.count(chr(10)) + 1} lines</small></summary>\n\n~~~~ {lang}\n{text}\n~~~~\n\n</details>\n'
    if kind == "fig":
        src, (w, h) = image(a[0])
        return f'<figure>\n<img src="{src}" width="{w}" height="{h}" loading="lazy" alt="{alt(a[1])}">' + cap(a[1])
    if kind == "compare":
        (s1, (w, h)), (s2, _) = image(a[0]), image(a[1])
        return (f'<figure>\n<div class="compare" style="--at:50%;max-width:{w}px">'
                f'<img src="{s1}" width="{w}" height="{h}" alt="{alt(a[2])}"><img class="top" src="{s2}" width="{w}" height="{h}" alt="{alt(a[3])}">'
                f'<span class="l">{a[2]}</span><span class="r">{a[3]}</span><i></i>'
                f'<input type="range" min="0" max="100" value="50" aria-label="Slide between: {alt(a[2])}, and {alt(a[3])}"></div>' + cap(a[4]))
    svg = (figures.PLOTS if kind == "plot" else figures.DIAGRAMS)[a[0]]()
    return f'<figure class="{kind}">\n{svg}' + cap(a[1])

pages = []
for p in sorted((HERE / "src").glob("*.md"), key=lambda p: (p.stem[0].isalpha(), p.stem)):
    text = p.read_text()
    pages.append((p.stem, re.match(r"# (.+)", text).group(1), text))

def label(stem):
    n = stem.split("_")[0]
    return "" if n == "00" else (n.lstrip("0"))

def nav(current):
    out = []
    for stem, title, _ in pages:
        n = stem.split("_")[0]
        if n in PARTS: out.append(f"<h2>{PARTS[n]}</h2>")
        cls = ' aria-current="page"' if stem == current else ""
        out.append(f'<a href="{name(stem)}"{cls}><b>{label(stem)}</b>{html.escape(title)}</a>')
    return "\n".join(out)

def name(stem): return "index.html" if stem.startswith("00") else stem + ".html"

bodies = {}
template = (HERE / "template.html").read_text()
for i, (stem, title, text) in enumerate(pages):
    text = re.sub(r"^\{\{(\w+) (.+)\}\}$", directive, text, flags=re.M)
    body = subprocess.run(["pandoc", "-f", "markdown-implicit_figures", "-t", "html5", "--mathml", "--wrap=none"],
                          input=text, capture_output=True, text=True, check=True)
    notes = [l for l in body.stderr.splitlines() if l and "--mathml" not in l]      # newer pandocs rename that flag
    if notes: print(stem, *notes)
    body = body.stdout
    if label(stem):
        kind = "Appendix" if label(stem).isalpha() else "Chapter"
        body = re.sub(r"(<h1[^>]*>)", rf'<p class="kicker">{kind} {label(stem)}</p>\n\1', body, count=1)
    bodies[stem] = body
    links = ""
    if i > 0: links += f'<a rel="prev" href="{name(pages[i-1][0])}"><small>Previous</small>{html.escape(pages[i-1][1])}</a>'
    if i + 1 < len(pages): links += f'<a rel="next" href="{name(pages[i+1][0])}"><small>Next</small>{html.escape(pages[i+1][1])}</a>'
    page = template.replace("%TITLE%", html.escape(title)).replace("%NAV%", nav(stem)).replace("%BODY%", body).replace("%LINKS%", links)
    (HERE / name(stem)).write_text(page)
print(f"built {len(pages)} pages: open {HERE / 'index.html'}")

# --- one long page, printed to PDF -------------------------------------------
def for_print(stem, body):
    """Make ids unique across chapters, point links between pages at them, and unfold everything."""
    body = re.sub(r' id="([^"]+)"', rf' id="{stem}--\1"', body)
    body = re.sub(r'href="#([^"]+)"', rf'href="#{stem}--\1"', body)
    body = re.sub(r'href="(\w+)\.html"', lambda m: f'href="#{"00_index" if m[1] == "index" else m[1]}"', body)
    body = body.replace("<details", "<details open").replace(' loading="lazy"', "").replace("Drag to compare. ", "")
    def wide(m):                                 # strips go below each other, the rest side by side
        return m[0].replace('class="compare"', 'class="compare stacked"') if int(m[1]) > 3 * int(m[2]) else m[0]
    body = re.sub(r'<div class="compare".*?width="(\d+)" height="(\d+)"', wide, body)
    body = re.sub(r"(?s)<pre.*?</pre>", lambda m: f'<div class="short">{m[0]}</div>' if m[0].count("\n") < 22 else m[0], body)
    return f'<section id="{stem}">{body}</section>'

def contents(page_of):
    rows = []
    for stem, title, _ in pages[1:]:
        n = stem.split("_")[0]
        if n in PARTS: rows.append(f"<h2>{PARTS[n]}</h2>")
        rows.append(f'<a href="#{stem}"><b>{label(stem)}</b><span>{html.escape(title)}</span><i>{page_of.get(stem, "")}</i></a>')
    return '<section class="toc"><p class="h1">Contents</p>' + "".join(rows) + "</section>"

def make_pdf():
    chrome = next((c for c in ("google-chrome-stable", "google-chrome", "chromium", "chromium-browser") if shutil.which(c)), None)
    if not chrome or not shutil.which("pdftotext"): sys.exit("--pdf needs Chrome or Chromium, and pdftotext")
    out, page = HERE / "light-simulated.pdf", HERE / "print.html"
    parts = [for_print(stem, bodies[stem]) for stem, _, _ in pages]
    page_of = {}
    with tempfile.TemporaryDirectory() as profile:
        for _ in range(2):                       # first to learn the page numbers, then to print them
            page.write_text('<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><title>Light, Simulated</title>'
                            '<link rel="stylesheet" href="style.css"><link rel="stylesheet" href="print.css"></head><body><main>'
                            + parts[0] + contents(page_of) + "".join(parts[1:]) + "</main></body></html>")
            subprocess.run([chrome, "--headless=new", "--disable-gpu", f"--user-data-dir={profile}", "--no-pdf-header-footer",
                            "--generate-pdf-document-outline", f"--print-to-pdf={out}", page.as_uri()], check=True, capture_output=True, timeout=300)
            sheets = subprocess.run(["pdftotext", "-layout", out, "-"], capture_output=True, text=True, check=True).stdout.split("\f")
            for stem, _, _ in pages[1:]:
                kind = "Appendix" if label(stem).isalpha() else "Chapter"
                page_of[stem] = next(i + 1 for i, t in enumerate(sheets) if re.match(rf"\s*{kind} {label(stem)}\s*\n", t))
    page.unlink()
    print(f"made {out}, {len(sheets) - 1} pages")

if "--pdf" in sys.argv: make_pdf()
