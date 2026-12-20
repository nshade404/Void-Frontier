import numpy as np, json, colorsys, os
from PIL import Image, ImageFilter
from scipy.ndimage import map_coordinates, gaussian_filter
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Saved", "Import", "HexMap"); os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(1977)
COLS, ROWS, N = 12, 6, 256

def fbm(n, rng, octaves=6, base=4, persist=0.55):
    out = np.zeros((n, n)); amp = 1.0; tot = 0
    for o in range(octaves):
        g = base * 2**o
        small = rng.random((g + 1, g + 1))
        img = Image.fromarray((small * 255).astype(np.uint8)).resize((n, n), Image.BICUBIC)
        out += amp * np.asarray(img, float) / 255; tot += amp; amp *= persist
    return out / tot

def warped(n, rng):
    wx, wy = fbm(n, rng, 4, 3), fbm(n, rng, 4, 3)
    f = fbm(n, rng)
    yy, xx = np.mgrid[0:n, 0:n].astype(float)
    return map_coordinates(f, [(yy + (wy - .5) * n * .35) % n, (xx + (wx - .5) * n * .35) % n], order=1, mode="wrap")

def norm(a):
    a = a - a.min(); return a / max(a.max(), 1e-6)

def hsv(h, s, v): return np.array(colorsys.hsv_to_rgb(h % 1, s, v))

yy, xx = np.mgrid[0:N, 0:N].astype(float)
cx = cy = (N - 1) / 2
R = N / 2 - 3
# flat-top hex distance (1 at edge)
dx, dy = np.abs(xx - cx), np.abs(yy - cy)
hexd = np.maximum(dy / (R * np.sqrt(3) / 2), (dx * np.sqrt(3) / 2 + dy / 2) / (R * np.sqrt(3) / 2))
inside = np.clip((1 - hexd) * R, 0, 1)
edge = np.clip(1 - np.abs(hexd - 0.985) * R / 1.6, 0, 1)

def nebula(rng):
    h0 = rng.random()
    cols = [hsv(h0 + rng.uniform(-.08, .08) + k * rng.choice([.12, .5, .6, .85]), rng.uniform(.5, .9), 1) for k in range(3)]
    d1, d2, d3 = norm(warped(N, rng)), norm(warped(N, rng)), norm(fbm(N, rng, 6, 6))
    d1 = np.clip((d1 - .35) / .65, 0, 1) ** 1.6
    d2 = np.clip((d2 - .45) / .55, 0, 1) ** 2
    rgb = d1[..., None] * cols[0] + d2[..., None] * cols[1] * .8 + (d1 * d3)[..., None] * cols[2] * .5
    dens = np.clip(d1 + d2 * .7, 0, 1)
    rgb = np.clip(rgb * 1.7, 0, 1)
    # stars inside the hex
    for _ in range(rng.integers(10, 30)):
        x, y, r = rng.uniform(0, N), rng.uniform(0, N), rng.choice([.6, .8, 1.2, 1.8], p=[.5, .3, .15, .05])
        g = np.exp(-((xx - x) ** 2 + (yy - y) ** 2) / (2 * r * r))[..., None]
        rgb = rgb + (1 - rgb) * g; dens = np.maximum(dens, g[..., 0])
    a = np.clip(.3 + dens * .7, 0, 1) * inside
    return np.dstack([rgb, a])

def over(rgb, a, c, m):
    m = np.clip(m, 0, 1)[..., None]
    return rgb * (1 - m) + np.asarray(c) * m, np.maximum(a, m[..., 0])

def spherical(f, nx, ny, rot):
    # wrap a flat noise map around the visible hemisphere
    u = (np.arcsin(np.clip(nx, -1, 1)) / np.pi + .5) * .5 + rot * .49
    v = np.arcsin(np.clip(ny, -1, 1)) / np.pi + .5
    n = f.shape[0]
    return map_coordinates(f, [v * (n - 1), u * (n - 1)], order=1, mode="wrap")

PLANET_TYPES = {"RockyPlanet": ["terran", "desert", "lava", "barren", "toxic", "ocean", "rust"],
                "IcePlanet": ["ice", "glacier", "frost", "crystal", "methane"],
                "GasGiant": ["banded", "ice_giant", "storm", "turbulent", "hazy"]}
_used = {}
_hue = [rng.random()]

def next_hue():
    _hue[0] = (_hue[0] + 0.6180339887) % 1
    return _hue[0]

def planet(kind, rng):
    pool = PLANET_TYPES[kind]
    i = _used.get(kind, 0); _used[kind] = i + 1
    if i % len(pool) == 0: rng.shuffle(pool)
    sub = pool[i % len(pool)]
    h = next_hue()
    gas = kind == "GasGiant"
    r = N * (rng.uniform(.2, .27) if gas else rng.uniform(.14, .21))
    squash = rng.uniform(1.0, 1.12) if gas else 1.0
    ang = rng.uniform(0, 2 * np.pi)
    light = (np.cos(ang) * .6, np.sin(ang) * .6)
    nx, ny = (xx - cx) / r, (yy - cy) / r * squash
    d = np.sqrt(nx * nx + ny * ny)
    nz = np.sqrt(np.clip(1 - d * d, 0, 1))
    lz = np.sqrt(1 - light[0] ** 2 - light[1] ** 2)
    shade = np.clip(nx * light[0] + ny * light[1] + nz * lz, 0, 1) ** rng.uniform(.6, 1.1) * .92 + .08
    disk = np.clip((1 - d) * r, 0, 1)
    rot = rng.random()
    f1 = norm(fbm(N, rng, 6, int(rng.integers(3, 7))))
    f2 = norm(fbm(N, rng, 5, int(rng.integers(4, 9))))
    s1, s2 = spherical(f1, nx, ny, rot), spherical(f2, nx, ny, rot)
    lat = ny
    if sub in PLANET_TYPES["GasGiant"]:
        freq = {"ice_giant": rng.uniform(4, 8), "hazy": rng.uniform(5, 10)}.get(sub, rng.uniform(10, 26))
        warp = 12 if sub == "turbulent" else rng.uniform(2, 5)
        b = norm(np.sin(lat * freq + s1 * warp) + .5 * np.sin(lat * freq * 2.3 + s2 * 3))
        hh = h
        c1, c2, c3 = hsv(hh, rng.uniform(.15, .35) if sub in ("ice_giant", "hazy") else rng.uniform(.45, .85), 1), hsv(hh + rng.uniform(-.1, .1), rng.uniform(.2, .6), .6), hsv(hh + .5, .4, .9)
        tex = c1 * b[..., None] + c2 * (1 - b[..., None])
        if sub == "storm" or rng.random() < .4:
            sx, sy = rng.uniform(-.5, .5), rng.uniform(-.5, .5)
            sp = np.exp(-(((nx - sx) / .22) ** 2 + ((ny - sy) / .12) ** 2))
            tex = tex * (1 - sp[..., None]) + c3 * sp[..., None]
    elif sub in ("terran", "ocean"):
        sea = hsv(rng.uniform(.52, .66), rng.uniform(.5, .9), rng.uniform(.4, .7))
        land = hsv(h, rng.uniform(.35, .7), rng.uniform(.4, .75))
        lvl = .62 if sub == "ocean" else rng.uniform(.4, .55)
        m = np.clip((s1 - lvl) * 12, 0, 1)
        tex = sea * (1 - m[..., None]) + land * m[..., None]
        cloud = np.clip((s2 - rng.uniform(.5, .65)) * 4, 0, 1) * .8
        tex = tex * (1 - cloud[..., None]) + cloud[..., None]
        cap = np.clip((np.abs(lat) - rng.uniform(.75, .9)) * 10, 0, 1)
        tex = tex * (1 - cap[..., None]) + cap[..., None] * .95
    elif sub == "lava":
        crack = np.clip(1 - np.abs(s1 - .5) * rng.uniform(14, 24), 0, 1)
        rock = hsv(h, .3, .18) * (.6 + .4 * s2[..., None])
        tex = rock * (1 - crack[..., None]) + hsv(rng.uniform(0, .1), .9, 1) * crack[..., None]
    elif sub in PLANET_TYPES["IcePlanet"]:
        base = hsv(h, {"methane": .45, "crystal": .3}.get(sub, rng.uniform(.05, .25)), rng.uniform(.8, 1))
        deep = hsv(h if sub == "frost" else .58, .5, .55)
        crack = np.clip(1 - np.abs(s2 - .5) * (30 if sub == "crystal" else 18), 0, 1) * (sub not in ("frost", "methane"))
        tex = base * (.7 + .3 * s1[..., None]) * (1 - crack[..., None] * .7) + deep * crack[..., None] * .7
    elif sub == "toxic":
        sw = norm(np.sin((s1 + lat * .3) * rng.uniform(12, 20)))
        tex = hsv(rng.uniform(.15, .3), .7, .8) * sw[..., None] + hsv(h, .5, .45) * (1 - sw[..., None])
    else:  # desert, barren, rust
        sat = {"desert": .45, "barren": .04, "rust": .7}[sub]
        hh = {"desert": rng.uniform(.07, .13), "barren": h, "rust": rng.uniform(0, .05)}[sub]
        tex = hsv(hh, sat, .5) * (1 - s1[..., None]) + hsv(hh + .02, sat * .8, .9) * s1[..., None]
        if sub == "desert":
            dune = norm(np.sin(lat * rng.uniform(20, 40) + s2 * 6)) * .25
            tex = tex * (1 - dune[..., None] * .5)
    if sub in ("barren", "rust", "desert", "frost", "lava") and rng.random() < .85:
        for _ in range(int(rng.integers(6, 22))):
            px, py, pr = rng.uniform(-.8, .8), rng.uniform(-.8, .8), rng.uniform(.04, .16)
            dd = np.sqrt((nx - px) ** 2 + (ny - py) ** 2) / pr
            tex = tex * (1 - (np.clip(1 - dd, 0, 1) * .45)[..., None]) + (np.exp(-((dd - 1) / .15) ** 2) * .25)[..., None]
    rgb = np.clip(tex, 0, 1) * shade[..., None] * (disk > 0)[..., None]
    a = disk.copy()
    if rng.random() < (.8 if sub != "barren" else .2):
        rim = np.exp(-((d - 1) * r / rng.uniform(2, 5)) ** 2) * (d > .9)
        rgb, a = over(rgb, a, hsv(rng.random() if sub == "toxic" else rng.uniform(.5, .62) if sub in ("terran", "ocean", "ice", "glacier", "ice_giant") else h, .6, 1), rim * rng.uniform(.4, .8))
    out_rgb, out_a = np.zeros_like(rgb), np.zeros_like(a)
    ring_front = None
    if (gas and rng.random() < .65) or (not gas and rng.random() < .15):
        tilt = rng.uniform(-.5, .5); flat = rng.uniform(.15, .45)
        rx0, ry0 = xx - cx, yy - cy
        rx = rx0 * np.cos(tilt) + ry0 * np.sin(tilt); ry = -rx0 * np.sin(tilt) + ry0 * np.cos(tilt)
        rd = np.sqrt((rx / (r * rng.uniform(1.7, 2.1))) ** 2 + (ry / (r * rng.uniform(1.7, 2.1) * flat)) ** 2)
        inner, width = rng.uniform(.62, .78), rng.uniform(.12, .3)
        bands = .6 + .4 * np.sin(rd * rng.uniform(40, 90))
        ring = np.clip(1 - np.abs(rd - (inner + width / 2)) / (width / 2), 0, 1) ** .5 * bands * rng.uniform(.5, .9)
        rc = hsv(rng.random(), rng.uniform(.1, .45), rng.uniform(.75, 1))
        back = ring * (ry < 0)
        out_rgb, out_a = over(out_rgb, out_a, rc * .7, back)
        ring_front = (ring * (ry >= 0), rc)
    out_rgb = out_rgb * (1 - a[..., None]) + rgb * a[..., None]; out_a = np.maximum(out_a, a)
    if ring_front is not None:
        out_rgb, out_a = over(out_rgb, out_a, ring_front[1], ring_front[0])
    for _ in range(int(rng.choice([0, 0, 1, 1, 2]))):
        ma = rng.uniform(0, 2 * np.pi); md = r * rng.uniform(1.4, 2.2); mr = rng.uniform(3, 7)
        mx, my = cx + np.cos(ma) * md, cy + np.sin(ma) * md
        mdd = np.sqrt((xx - mx) ** 2 + (yy - my) ** 2) / mr
        msh = np.clip(((xx - mx) * light[0] + (yy - my) * light[1]) / mr * .5 + .6, .1, 1)
        out_rgb, out_a = over(out_rgb, out_a, (hsv(rng.random(), .15, .85)[None, None, :] * msh[..., None]), np.clip((1 - mdd) * mr, 0, 1))
    return np.dstack([np.clip(out_rgb, 0, 1), np.clip(out_a, 0, 1)]), sub

def body(kind, rng):
    if kind in ("RockyPlanet", "IcePlanet", "GasGiant"): return planet(kind, rng)
    rgb = np.zeros((N, N, 3)); a = np.zeros((N, N)); sub = kind
    if kind == "Star":
        pool = PLANET_TYPES.setdefault("Star", ["red_dwarf", "yellow", "white", "blue_giant", "binary", "orange"])
        i = _used.get("Star", 0); _used["Star"] = i + 1
        if i % len(pool) == 0: rng.shuffle(pool)
        cls = pool[i % len(pool)]
        sub = cls
        hue, sat, size = {"red_dwarf": (.0, .75, .09), "yellow": (.12, .5, .13), "white": (.6, .08, .12),
                          "blue_giant": (.6, .6, .19), "binary": (rng.random(), .5, .09), "orange": (.07, .7, .15)}[cls]
        centers = [(cx, cy)] if cls != "binary" else [(cx - N * .1, cy - N * .03), (cx + N * .1, cy + N * .03)]
        for k, (sx, sy) in enumerate(centers):
            col = hsv(hue + k * .45, sat, 1); r = N * size * (1 if k == 0 else .7)
            d = np.sqrt((xx - sx) ** 2 + (yy - sy) ** 2)
            core = np.clip((r - d) / 2, 0, 1)
            halo = np.exp(-(d / (r * rng.uniform(1.3, 2))) ** 2)
            ang = np.arctan2(yy - sy, xx - sx) + rng.uniform(0, np.pi)
            rays = np.exp(-(d / (N * rng.uniform(.3, .45))) ** 2) * (np.abs(np.cos(rng.choice([2, 3]) * ang)) ** 40) * .8
            spot = np.clip((norm(fbm(N, rng, 4, 8)) - .5), 0, 1) * core
            rgb = rgb + col * (halo + rays)[..., None] + core[..., None] * (1 - spot[..., None] * .6) * (col * .3 + .7)
            a = np.maximum(a, np.clip(core + halo + rays, 0, 1))
    elif kind == "AsteroidBelt":
        tilt = rng.uniform(-.6, .6); flat = rng.uniform(.3, .7); rad = rng.uniform(.22, .34) * N
        hue, sat = rng.random(), rng.uniform(.05, .4)
        for _ in range(int(rng.integers(80, 200))):
            t = rng.uniform(0, 2 * np.pi); rr = rng.normal(rad, N * rng.uniform(.02, .06))
            x0, y0 = np.cos(t) * rr, np.sin(t) * rr * flat
            x, y = cx + x0 * np.cos(tilt) - y0 * np.sin(tilt), cy + x0 * np.sin(tilt) + y0 * np.cos(tilt)
            s = rng.choice([1, 1.6, 2.5, 3.8], p=[.4, .3, .2, .1]) * rng.uniform(.8, 1.3)
            e = rng.uniform(.6, 1)
            m = np.clip(np.exp(-((xx - x) ** 2 / (2 * s * s) + (yy - y) ** 2 / (2 * (s * e) ** 2))) * 2.5, 0, 1)
            rgb, a = over(rgb, a, hsv(hue, sat, rng.uniform(.35, .9)), m)
        if rng.random() < .5:
            dust = np.exp(-((np.sqrt(((xx - cx) * np.cos(tilt) + (yy - cy) * np.sin(tilt)) ** 2 + ((-(xx - cx) * np.sin(tilt) + (yy - cy) * np.cos(tilt)) / flat) ** 2) - rad) / (N * .05)) ** 2) * .25
            rgb = rgb + hsv(hue, sat, .6) * dust[..., None] * (1 - a[..., None]); a = np.maximum(a, dust)
    elif kind == "BlackHole":
        d = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)
        tilt = rng.uniform(-.4, .4)
        rx0, ry0 = xx - cx, yy - cy
        rx, ry = rx0 * np.cos(tilt) + ry0 * np.sin(tilt), -rx0 * np.sin(tilt) + ry0 * np.cos(tilt)
        rx, ry = rx / (N * .36), ry / (N * rng.uniform(.07, .14))
        disk = np.clip(1 - np.abs(np.sqrt(rx * rx + ry * ry) - .7) / .3, 0, 1) ** 1.5
        halo = np.clip(1 - np.abs(d - N * .1) / (N * .03), 0, 1)
        lum = np.clip(disk + halo, 0, 1)
        rgb = hsv(rng.random(), rng.uniform(.5, .9), 1) * lum[..., None]
        hole = d < N * .085
        rgb[hole] = 0
        a = np.clip(lum + hole, 0, 1)
    return np.dstack([np.clip(rgb, 0, 1), np.clip(a, 0, 1)]), sub

def save(arr, name):
    Image.fromarray((np.clip(arr, 0, 1) * 255).astype(np.uint8), "RGBA").save(f"{OUT}/{name}.png")

# starfield background
W, H = 4096, 2048
sf = np.zeros((H, W, 3), np.float32)
n = 9000
xs, ys = rng.integers(0, W, n), rng.integers(0, H, n)
mag = rng.power(6, n) ** 0 * rng.random(n) ** 3
for x, y, m in zip(xs, ys, mag): sf[y, x] = min(1, .25 + m)
sf = gaussian_filter(sf, (.6, .6, 0)) * 2.5
big = Image.new("RGB", (W, H))
for _ in range(220):
    x, y = rng.integers(13, W - 13), rng.integers(13, H - 13)
    r = rng.choice([1.2, 1.8, 2.6, 3.6], p=[.5, .3, .15, .05])
    x0, y0 = int(x - 12), int(y - 12)
    gy, gx = np.mgrid[0:25, 0:25]
    g = np.exp(-((gx - 12) ** 2 + (gy - 12) ** 2) / (2 * r * r))
    tint = hsv(rng.choice([.6, .1, .0]), rng.uniform(0, .25), 1)
    sf[y0:y0 + 25, x0:x0 + 25] += g[..., None] * tint
Image.fromarray((np.clip(sf, 0, 1) * 255).astype(np.uint8)).save(f"{OUT}/T_Starfield.png")

save(np.dstack([np.ones((N, N, 3)) * [.55, .75, 1.0], edge * .6]), "T_HexFrame")

def unknown_tile():
    from PIL import ImageDraw, ImageFont
    fill = np.dstack([np.ones((N, N, 3)) * [.025, .03, .05] * (1 - edge[..., None]) + np.array([.3, .38, .5]) * edge[..., None], np.maximum(inside, edge * .7)])
    img = Image.fromarray((fill * 255).astype(np.uint8), "RGBA")
    try: font = ImageFont.truetype("DejaVuSans-Bold.ttf", int(N * .45))
    except OSError: font = ImageFont.load_default(size=int(N * .45))
    ImageDraw.Draw(img).text((N / 2, N / 2), "?", font=font, fill=(150, 170, 205, 235), anchor="mm")
    img.save(f"{OUT}/T_HexUnknown.png")
unknown_tile()

def station(rng):
    from PIL import ImageDraw
    K = 4  # supersample
    img = Image.new("RGBA", (N * K, N * K)); d = ImageDraw.Draw(img)
    c0 = N * K / 2
    hue = rng.random()
    metal = lambda v: tuple(int(x * 255) for x in hsv(hue, rng.uniform(.0, .15), v)) + (255,)
    accent = tuple(int(x * 255) for x in hsv(hue, .8, 1)) + (255,)
    rot = rng.uniform(0, np.pi)
    style = rng.integers(3)
    ring_r = N * K * rng.uniform(.24, .34)
    flat = rng.uniform(.45, 1.0) if style != 2 else 1.0
    # solar panel arms
    for k in range(int(rng.choice([2, 3, 4]))):
        a = rot + k * 2 * np.pi / rng.choice([2, 3, 4]) + np.pi / 4
        L = N * K * rng.uniform(.3, .44); wdt = N * K * rng.uniform(.03, .05)
        ca, sa = np.cos(a), np.sin(a)
        for j in range(int(rng.integers(2, 4))):
            t0 = L * (.45 + j * .18); t1 = t0 + L * .15
            pts = [(c0 + ca * t + -sa * o, c0 + sa * t + ca * o) for t, o in ((t0, -wdt), (t1, -wdt), (t1, wdt), (t0, wdt))]
            d.polygon(pts, fill=tuple(int(x * 255) for x in hsv(.6 + rng.uniform(-.05, .05), .6, .55)) + (255,), outline=metal(.8))
        d.line([(c0, c0), (c0 + ca * L, c0 + sa * L)], fill=metal(.6), width=int(K * 2))
    if style in (0, 2):
        for rr in ([ring_r] if style == 0 else [ring_r, ring_r * .65]):
            box = [c0 - rr, c0 - rr * flat, c0 + rr, c0 + rr * flat]
            d.ellipse(box, outline=metal(.75), width=int(K * rng.uniform(4, 7)))
            for k in range(int(rng.choice([3, 4, 6]))):
                a = rot + k * 2 * np.pi / 6
                d.line([(c0, c0), (c0 + np.cos(a) * rr, c0 + np.sin(a) * rr * flat)], fill=metal(.55), width=int(K * 2))
    else:  # modular truss station
        for k in range(int(rng.integers(3, 6))):
            a = rot + rng.uniform(0, 2 * np.pi); t = N * K * rng.uniform(.1, .22)
            x, y = c0 + np.cos(a) * t, c0 + np.sin(a) * t; m = N * K * rng.uniform(.04, .07)
            d.line([(c0, c0), (x, y)], fill=metal(.55), width=int(K * 3))
            d.rectangle([x - m, y - m * .6, x + m, y + m * .6], fill=metal(rng.uniform(.45, .7)), outline=metal(.85))
    hub = N * K * rng.uniform(.06, .1)
    d.ellipse([c0 - hub, c0 - hub, c0 + hub, c0 + hub], fill=metal(.7), outline=metal(.95), width=K * 2)
    d.ellipse([c0 - hub * .45, c0 - hub * .45, c0 + hub * .45, c0 + hub * .45], fill=accent)
    for _ in range(int(rng.integers(6, 14))):
        a = rng.uniform(0, 2 * np.pi); t = rng.uniform(.3, 1) * ring_r
        x, y = c0 + np.cos(a) * t, c0 + np.sin(a) * t * flat; lr = K * rng.uniform(1.5, 2.5)
        d.ellipse([x - lr, y - lr, x + lr, y + lr], fill=accent if rng.random() < .6 else (255, 80, 60, 255))
    img = img.resize((N, N), Image.LANCZOS)
    arr = np.asarray(img, float) / 255
    glow = gaussian_filter(arr[..., 3], 3) * .35
    rgb = arr[..., :3] + np.asarray(hsv(hue, .7, 1)) * glow[..., None] * (1 - arr[..., 3:])
    return np.dstack([np.clip(rgb, 0, 1), np.clip(np.maximum(arr[..., 3], glow), 0, 1)])

def ion_star(rng):
    hue = rng.choice([.5, .55, .6, .7, .78, .45]) + rng.uniform(-.03, .03)
    col = hsv(hue, .65, 1)
    d = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)
    r = N * rng.uniform(.07, .11)
    core = np.clip((r - d) / 2, 0, 1)
    halo = np.exp(-(d / (r * rng.uniform(1.6, 2.4))) ** 2)
    arcs = np.zeros((N, N))
    for _ in range(int(rng.integers(5, 11))):
        a = rng.uniform(0, 2 * np.pi); x, y = cx + np.cos(a) * r, cy + np.sin(a) * r
        L = rng.uniform(.25, .45) * N; steps = 40
        for k in range(steps):
            a += rng.normal(0, .35); x += np.cos(a) * L / steps; y += np.sin(a) * L / steps
            if 0 <= int(y) < N and 0 <= int(x) < N: arcs[int(y), int(x)] = 1 - k / steps * .6
            if rng.random() < .06:
                b = a + rng.choice([-1, 1]) * rng.uniform(.5, 1); bx, by = x, y
                for j in range(12):
                    b += rng.normal(0, .4); bx += np.cos(b) * L / steps; by += np.sin(b) * L / steps
                    if 0 <= int(by) < N and 0 <= int(bx) < N: arcs[int(by), int(bx)] = .6
    arcs = np.clip(gaussian_filter(arcs, .7) * 3, 0, 1) + gaussian_filter(arcs, 3) * 4
    pulse = np.clip(1 - np.abs(d - r * rng.uniform(2, 2.8)) / (N * .01), 0, 1) * .5
    rgb = col * (halo + arcs + pulse)[..., None] + core[..., None]
    a = np.clip(core + halo + arcs + pulse, 0, 1)
    return np.dstack([np.clip(rgb, 0, 1), a])

def player_ship():
    from PIL import ImageDraw
    K = 4; img = Image.new("RGBA", (N * K, N * K)); d = ImageDraw.Draw(img); u = N * K / 256
    # nose points to screen-right
    hull = [(200, 128), (150, 108), (95, 96), (60, 70), (72, 104), (62, 128), (72, 152), (60, 186), (95, 160), (150, 148)]
    d.polygon([(x * u, y * u) for x, y in hull], fill=(205, 210, 220, 255), outline=(255, 160, 60, 255), width=int(3 * u))
    d.polygon([(x * u, y * u) for x, y in [(170, 128), (140, 118), (140, 138)]], fill=(90, 200, 255, 255))
    for y in (112, 144):
        d.ellipse([(48 * u, (y - 7) * u), (66 * u, (y + 7) * u)], fill=(255, 150, 40, 255))
    img = img.resize((N, N), Image.LANCZOS)
    arr = np.asarray(img, float) / 255
    glow = gaussian_filter(arr[..., 3], 4) * .5
    rgb = arr[..., :3] + np.array([1, .6, .2]) * glow[..., None] * (1 - arr[..., 3:])
    save(np.dstack([np.clip(rgb, 0, 1), np.clip(np.maximum(arr[..., 3], glow), 0, 1)]), "T_PlayerShip")
player_ship()

# Texture pools. The game picks from these without replacement, so no art repeats within a map.
POOLS = {"Station": 8, "Nebula": 8, "AsteroidBelt": 6, "Planet": 60, "Star": 20, "BlackHole": 6, "IonStar": 10}
planet_kinds = ["RockyPlanet", "IcePlanet", "GasGiant"]
variants = {}
for kind, n in POOLS.items():
    for i in range(n):
        name = f"T_{kind}_{i:02d}"
        if kind == "Station": img = station(rng)
        elif kind == "Nebula": img = nebula(rng)
        elif kind == "IonStar": img = ion_star(rng)
        elif kind == "Planet":
            img, sub = planet(planet_kinds[i % 3], rng); variants[name] = sub
        else:
            img, sub = body(kind, rng); variants[name] = sub
        save(img, name)
json.dump(variants, open(f"{OUT}/variants.json", "w"), indent=1)
print({k: v for k, v in POOLS.items()})
