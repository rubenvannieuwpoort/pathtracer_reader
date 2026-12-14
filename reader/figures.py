"""Charts and drawings for the reader, as inline SVG that follows the page's colours."""
import csv, html, json, math, pathlib

OUT = pathlib.Path(__file__).parent.parent / "code" / "out"
DATA = pathlib.Path(__file__).parent / "data"          # a kept copy, so the reader builds without rendering

def read(name):
    src, kept = OUT / name, DATA / name
    if src.exists():
        DATA.mkdir(exist_ok=True); kept.write_text(src.read_text())
    rows = list(csv.DictReader(kept.open()))
    return {k: [float(r[k]) for r in rows] for k in rows[0]}

def chart(x, series, xname, yname, xlog=False, ylog=False, xticks=None, yticks=None, xfmt=str, yfmt=str, ylim=None, label_dy=None, label_at=None):
    """Lines, each named at its right end, or at label_at: (x, y) in data units. series: list of (name, values); None values are gaps."""
    W, H, L, R, T, B = 700, 360, 62, 138, 34, 48
    fx, fy = (math.log10 if xlog else float), (math.log10 if ylog else float)
    vals = [v for _, s in series for v in s if v is not None]
    x0, x1 = fx(min(x)), fx(max(x))
    y0, y1 = (fy(ylim[0]), fy(ylim[1])) if ylim else (fy(min(vals)), fy(max(vals)))
    X = lambda v: L + (fx(v) - x0) / (x1 - x0) * (W - L - R)
    Y = lambda v: H - B - (min(max(fy(v), y0), y1) - y0) / (y1 - y0) * (H - T - B)
    data = {"xname": xname, "x": [xfmt(v) for v in x], "px": [round(X(v), 1) for v in x],
            "series": [{"name": n, "v": [None if v is None else f"{v:.3g}" if abs(v) < 1000 else f"{v:,.0f}" for v in s]} for n, s in series]}
    o = [f'<svg viewBox="0 0 {W} {H}" role="img" aria-label="{html.escape(yname)} against {html.escape(xname)}" data-plot="{html.escape(json.dumps(data), quote=True)}">']
    for t in yticks:
        o.append(f'<line class="grid" x1="{L}" x2="{W-R}" y1="{Y(t):.1f}" y2="{Y(t):.1f}"/><text class="soft sm" x="{L-8}" y="{Y(t)+4:.1f}" text-anchor="end">{yfmt(t)}</text>')
    for t in xticks:
        o.append(f'<text class="soft sm" x="{X(t):.1f}" y="{H-B+18}" text-anchor="middle">{xfmt(t)}</text>')
    o.append(f'<text class="soft sm" x="{L}" y="{T-16}">{yname}</text><text class="soft sm" x="{(L+W-R)/2}" y="{H-8}" text-anchor="middle">{xname}</text>')
    o.append(f'<line class="thin cross" y1="{T}" y2="{H-B}" visibility="hidden"/>')
    for i, (n, s) in enumerate(series):
        pts = [(X(a), Y(b)) for a, b in zip(x, s) if b is not None]
        o.append(f'<polyline class="line c{i+1}" points="' + " ".join(f"{a:.1f},{b:.1f}" for a, b in pts) + '"/>')
        a, b = pts[-1]
        if label_at:
            o.append(f'<text class="sm" x="{X(label_at[i][0]):.1f}" y="{Y(label_at[i][1]):.1f}">{n}</text>')
            continue
        dy = label_dy[i] if label_dy else 0
        o.append(f'<circle class="f{i+1} ring" cx="{a:.1f}" cy="{b:.1f}" r="5"/><text class="sm" x="{a+10:.1f}" y="{b+4+dy:.1f}">{n}</text>')
    return "".join(o) + "</svg>"

def power(v):
    e = round(math.log10(v))
    sup = str(e).translate(str.maketrans("-0123456789", "⁻⁰¹²³⁴⁵⁶⁷⁸⁹"))
    return {0: "1", -1: "0.1", -2: "0.01", 1: "10", 2: "100", 3: "1,000"}.get(e, "10" + sup)

def count(v):
    return f"{v/1e6:.3g}M" if v >= 1e6 else f"{v/1e3:.3g}k" if v >= 1000 else f"{v:g}"

def p_convergence():
    d = read("02_convergence.csv")
    return chart(d["n"], [("uniform", d["uniform"]), ("p(x) = 2x", d["linear"])], "samples N", "typical error", True, True,
                 [1, 10, 100, 1000, 10000], [1e-3, 1e-2, 1e-1], count, power, (4e-4, 0.4), [-4, 6])

def p_fresnel():
    d = read("07_fresnel.csv")
    return chart(d["deg"], [("into glass (blue)", d["into_glass"]), ("out of glass (orange)", d["out_of_glass"]), ("gold, for blue light (green)", d["gold_r"])],
                 "angle from the normal, degrees", "fraction reflected", xticks=range(0, 91, 15), yticks=[0, .25, .5, .75, 1], xfmt=lambda v: f"{v:g}", ylim=(0, 1), label_at=[(62, .03), (45, .93), (20, .37)])

def p_ggx():
    d = read("08_ggx.csv")
    keep = [i for i, a in enumerate(d["deg"]) if a <= 90]
    s = lambda k: [max(d[k][i], 1e-4) for i in keep]
    return chart([d["deg"][i] for i in keep], [("roughness 0.2", s("r2")), ("roughness 0.4", s("r4")), ("roughness 0.8", s("r8"))],
                 "angle between facet and surface normal, degrees", "D, density of facets (log scale)", ylog=True, xticks=range(0, 91, 15), yticks=[.0001, .001, .01, .1, 1, 10, 100], xfmt=lambda v: f"{v:g}", yfmt=power, ylim=(1e-4, 300), label_dy=[0, 0, 0])

def p_bvh():
    d = read("10_bvh.csv")
    return chart(d["triangles"], [("every triangle", [v or None for v in d["every"]]), ("BVH, middle split", d["middle"]), ("BVH, SAH", d["sah"])],
                 "triangles in the mesh", "nanoseconds per ray", True, True, [1000, 10000, 100000, 1000000], [100, 1000, 10000, 100000, 1000000], count, count, (30, 3e6), [0, -6, 8])

def p_tone():
    d = read("13_tone.csv")
    return chart(d["stops"], [("clamp (blue)", d["clamp"]), ("ACES fit (orange)", d["aces"]), ("AgX (green)", d["agx"])], "stops above middle grey (each stop doubles the light)", "brightness on screen",
                 xticks=range(-6, 7, 2), yticks=[0, .25, .5, .75, 1], xfmt=lambda v: f"{v:+.3g}" if v else "0", ylim=(0, 1), label_at=[(0.3, .95), (-2.2, .06), (-5.6, .2)])

def p_error():
    d = read("14_error.csv")
    return chart(d["spp"], [("random", d["random"]), ("Sobol, scrambled", d["sobol"])], "samples per pixel", "relative squared error", True, True,
                 [1, 4, 16, 64, 256, 1024], [1e-3, 1e-2, 1e-1, 1, 10], lambda v: f"{v:g}", power, None, [-4, 6])

def p_points():
    d = read("14_points.csv")
    o = ['<svg viewBox="0 0 700 250" role="img" aria-label="256 points in a square, from three generators">']
    for k, (a, b, n) in enumerate([("rx", "ry", "random"), ("sx", "sy", "Sobol"), ("ox", "oy", "Sobol, Owen scrambled")]):
        x0 = k * 240
        o.append(f'<rect class="grid" x="{x0+.5}" y=".5" width="219" height="219"/><text class="sm" x="{x0}" y="242">{n}</text>')
        o += [f'<circle class="f1" cx="{x0+2+p*216:.1f}" cy="{2+q*216:.1f}" r="2"/>' for p, q in zip(d[a], d[b])]
    return "".join(o) + "</svg>"

PLOTS = dict(convergence=p_convergence, fresnel=p_fresnel, ggx=p_ggx, bvh=p_bvh, tone=p_tone, error=p_error, points=p_points)

# --- drawings ---------------------------------------------------------------
def svg(w, h, label, *parts): return f'<svg viewBox="0 0 {w} {h}" role="img" aria-label="{label}">' + "".join(parts) + "</svg>"
def line(a, b, c="ink"): return f'<line class="{c}" x1="{a[0]:.1f}" y1="{a[1]:.1f}" x2="{b[0]:.1f}" y2="{b[1]:.1f}"/>'
def text(x, y, s, c="", anchor="start"): return f'<text class="{c}" x="{x}" y="{y}" text-anchor="{anchor}">{s}</text>'
def dot(p, c="fi", r=4): return f'<circle class="{c}" cx="{p[0]}" cy="{p[1]}" r="{r}"/>'
def poly(pts, c): return f'<polygon class="{c}" points="' + " ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + '"/>'
def path(d, c="ink"): return f'<path class="{c}" d="{d}"/>'
def arrow(a, b, c="ink", f="fi"):
    ang = math.atan2(b[1] - a[1], b[0] - a[0]); s = 9
    tip = [(b[0], b[1])] + [(b[0] - s * math.cos(ang + k), b[1] - s * math.sin(ang + k)) for k in (.38, -.38)]
    return line(a, (b[0] - 6 * math.cos(ang), b[1] - 6 * math.sin(ang)), c) + poly(tip, f)

def d_camera():
    eye = (60, 130); o = []
    for i in range(7): o.append(line((200, 60 + i * 20), (206, 60 + i * 20), "ink"))
    o += [line((203, 60), (203, 180)), '<circle class="solid" cx="500" cy="120" r="62"/>']
    o += [arrow(eye, (441, 101), "ink c1", "f1"), arrow(eye, (640, 226), "ink c1", "f1"), arrow((441, 101), (392, 76), "ink c2", "f2")]
    o += [line((330, 226), (690, 226), "thin"), dot(eye), dot((441, 101)), text(46, 156, "eye"), text(203, 204, "image plane", "soft", "middle"),
          text(290, 102, "ray: o + t d"), text(452, 106, "hit"), text(398, 70, "normal"), text(500, 160, "sphere", "soft", "middle")]
    return svg(700, 245, "A ray from the eye through a pixel to a sphere", *o)

def d_radiance():
    p = (150, 190); o = [line((20, 190), (280, 190)), line(p, (150, 40), "thin dash"), text(156, 50, "n", "soft")]
    o += [path("M60 190 A90 90 0 0 1 240 190", "thin"), poly([p, (206, 119), (222, 136)], "area"), path("M206 119 A90 90 0 0 1 222 136", "ink c1")]
    o += [arrow((262, 76), (156, 183), "ink c1", "f1"), dot(p), text(228, 120, "dω"), text(172, 150, "θ"), path("M150 158 A32 32 0 0 1 173 167", "thin")]
    for k, (x, tilt) in enumerate([(400, 0), (580, 55)]):
        t = math.radians(tilt); w = 40
        spread = w / math.cos(t)
        o.append(line((x - 80, 190), (x + 80, 190)))
        for s in (-1, 1):
            a = (x + s * spread / 2 if tilt else x + s * w / 2, 190)
            b = (a[0] + 135 * math.sin(t), a[1] - 135 * math.cos(t))
            o.append(line(b, a, "thin"))
        hw = spread / 2
        o.append(f'<line x1="{x-hw:.1f}" x2="{x+hw:.1f}" y1="190" y2="190" class="c1" stroke-width="5"/>')
        o.append(text(x, 212, ["head-on: full strength", "tilted: spread by 1/cos θ"][k], "soft", "middle"))
    return svg(700, 225, "Solid angle above a point, and a beam spreading over a tilted surface", *o)

def d_path():
    eye, a, b, c, l = (40, 70), (210, 210), (400, 60), (520, 210), (640, 30)
    o = [line((120, 214), (690, 214)), line((300, 56), (470, 56)), '<rect class="f2" x="605" y="22" width="70" height="6"/>']
    o += [line(eye, a, "ink c1"), line(a, b, "ink c1"), line(b, c, "ink c1"), line(c, l, "ink c1"), *[dot(q, "f1", 5) for q in (eye, a, b, c)]]
    o += [text(24, 56, "camera"), text(210, 236, "β = color₁", "", "middle"), text(385, 44, "β = color₁ color₂", "", "middle"), text(520, 236, "β = color₁ color₂ color₃", "", "middle"),
          text(598, 18, "light: add β × emit", "", "middle")]
    return svg(700, 248, "A path from the camera to a light, with its throughput at each bounce", *o)

def d_nee():
    p = (170, 210); a, b = (430, 40), (560, 95); m = (495, 67.5)
    o = [line((40, 210), (330, 210)), poly([p, a, b], "area"), line(a, b, "ink c2"), arrow(p, (488, 71), "ink c1", "f1"), line(p, (170, 90), "thin dash")]
    o += [arrow(m, (473, 121), "thin", "fi"), dot(p), text(140, 232, "surface point"), text(570, 90, "light, area A"), text(178, 100, "n", "soft"), text(440, 138, "light's normal", "soft", "middle"),
          text(300, 130, "d", "", "end"), text(186, 168, "θ"), path("M170 175 A35 35 0 0 1 201 195", "thin"), text(476, 103, "θₗ", "", "end")]
    return svg(700, 245, "Sampling a point on a light and the angles involved", *o)

def d_refract():
    p = (200, 120); o = ['<rect class="area" x="40" y="120" width="320" height="110"/>', line((40, 120), (360, 120)), line((200, 15), (200, 225), "thin dash")]
    o += [arrow((100, 20), p), arrow(p, (300, 20), "ink c1", "f1"), arrow(p, (256, 222), "ink c2", "f2"), text(96, 40, "in", "", "end"), text(306, 40, "reflected, F"), text(262, 214, "refracted, 1 − F"), text(48, 220, "ior 1.5", "soft"), text(48, 110, "ior 1", "soft")]
    q = (540, 120); o += ['<rect class="area" x="420" y="120" width="260" height="110"/>', line((420, 120), (680, 120)), line((540, 15), (540, 225), "thin dash")]
    o += [arrow((440, 210), q), arrow(q, (640, 210), "ink c1", "f1"), text(550, 60, "beyond 41.8°, nothing", "soft"), text(550, 77, "gets out of the glass", "soft")]
    return svg(700, 240, "Reflection and refraction, and total internal reflection", *o)

def d_facets():
    pts = [(40, 170), (80, 150), (115, 176), (160, 146), (190, 170), (235, 152), (268, 178), (310, 150), (345, 172), (385, 148), (425, 175), (465, 152), (500, 174), (545, 150), (580, 172), (625, 152), (660, 170)]
    o = [poly(pts + [(660, 215), (40, 215)], "area"), path("M" + " L".join(f"{x} {y}" for x, y in pts))]
    o += [arrow((90, 40), (137, 161), "ink c1", "f1"), arrow((137, 161), (40, 68), "ink c1", "f1")]
    o += [arrow((300, 35), (327, 160), "ink c1", "f1"), arrow((327, 160), (352, 34), "ink c1", "f1"), arrow((600, 30), (563, 161), "ink c1", "f1"), arrow((563, 161), (514, 163), "ink c2", "f2")]
    o += [line((20, 162), (680, 162), "thin dash"), text(345, 238, "each facet is a tiny mirror; we only see their combined effect", "soft", "middle"), text(508, 142, "blocked by a neighbour", "", "end")]
    return svg(700, 250, "Light reflecting from the tilted facets of a rough surface", *o)

def d_bvh():
    o = []
    for x, y, w, h, c in [(10, 10, 320, 190, "ink"), (20, 30, 130, 110, "ink c1"), (180, 60, 140, 130, "ink c2"), (190, 70, 60, 60, "thin"), (235, 125, 78, 58, "thin"), (28, 38, 55, 50, "thin"), (85, 85, 58, 48, "thin")]:
        o.append(f'<rect class="{c}" x="{x}" y="{y}" width="{w}" height="{h}"/>')
    for x, y in [(35, 80), (55, 62), (92, 125), (115, 105), (196, 122), (220, 92), (242, 175), (278, 148)]: o.append(poly([(x, y), (x + 22, y - 4), (x + 10, y - 20)], "solid"))
    o += [arrow((0, 215), (345, 150), "ink", "fi"), text(22, 24, "A"), text(304, 54, "B")]
    P = {"r": (520, 30), "a": (430, 95), "b": (610, 95), "c": (390, 160), "d": (470, 160), "e": (570, 160), "f": (650, 160)}
    for u, v in ["ra", "rb", "ac", "ad", "be", "bf"]: o.append(line(P[u], P[v], "thin"))
    for k, p in P.items(): o.append(f'<circle class="solid" cx="{p[0]}" cy="{p[1]}" r="15"/>' + (text(p[0], p[1] + 5, {"a": "A", "b": "B"}[k], "", "middle") if k in "ab" else ""))
    o += [text(520, 200, "the ray misses A, so its whole half of the tree is skipped", "soft sm", "middle")]
    return svg(700, 225, "Nested boxes around triangles, and the tree they form", *o)

def d_lens():
    o = [line((250, 30), (250, 200), "thin"), path("M250 45 Q268 115 250 185 Q232 115 250 45", "solid"), line((480, 20), (480, 210), "thin dash"), line((60, 60), (60, 170))]
    f = (480, 85)
    for y in (60, 115, 170): o.append(line((250, y), f, "ink c1"))
    n = (600, 130)
    for y in (60, 115, 170): o.append(line((250, y), n, "thin"))
    img = (60, 115 + (115 - 85) * 190 / 230)
    for y in (60, 115, 170): o.append(line((250, y), img, "ink c1"))
    o += [dot(f, "f1", 5), dot(n, "f2", 5), text(480, 228, "plane in focus", "soft", "middle"), text(250, 228, "lens", "soft", "middle"), text(60, 195, "film", "soft", "middle"), text(492, 78, "sharp: all rays meet"), text(612, 134, "blurred")]
    return svg(700, 240, "A thin lens bringing one plane into focus", *o)

def d_march():
    o = [line((180, 190), (680, 190), "ink c1"), '<circle class="solid" cx="330" cy="70" r="62"/>', '<circle class="solid" cx="640" cy="160" r="70"/>']
    def dist(x): return min(math.hypot(x - 330, 120) - 62, math.hypot(x - 640, 30) - 70)
    x = 180
    while dist(x) > 2.5 and x < 680:
        d = dist(x); o.append(f'<circle class="thin" cx="{x:.1f}" cy="190" r="{d:.1f}"/>' + dot((round(x, 1), 190), "f1", 4)); x += d
    o.append(dot((round(x, 1), 190), "f2", 5)); o.append(text(30, 345, "each circle is empty space, guaranteed by the distance function, so stepping to its edge is safe", "soft"))
    return svg(700, 355, "A ray advancing in steps given by a distance function", *o)

DIAGRAMS = dict(camera=d_camera, radiance=d_radiance, path=d_path, nee=d_nee, refract=d_refract, facets=d_facets, bvh=d_bvh, lens=d_lens, march=d_march)
