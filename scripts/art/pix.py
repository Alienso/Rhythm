"""Tiny dependency-free pixel art toolkit (Python 3.8+, standard library only).

Shapes are "sculpted" with a z-buffer and lit, then every pixel is snapped to a
short hand-picked colour ramp. That gives the chunky pre-rendered look of 90s
shooters while keeping the palette under control.
"""
import math
import struct
import zlib


def ramp(text):
    return [tuple(int(c[i:i + 2], 16) for i in (0, 2, 4)) for c in text.split()]


# Every ramp runs dark -> light. Shadows lean purple, highlights lean yellow.
BONE = ramp("1c1016 3a2427 664538 96714f c4a072 e6cd9c fff3d2")
IRON = ramp("0e0b11 1b1720 2e2832 473e49 6b616a 988d8f cfc5bd")
HORN = ramp("120c12 241820 3c2829 5a3f36 7d5d48 a68563 d0b288")
FLESH = ramp("1a0811 390d18 65151c 962822 c0452c e07648 f5b078")
STONE = ramp("130c11 231619 38241f 523629 6f4b37 8f664a b38a66")
EMBER = ramp("35090f 74110f b4220d e4480f fb8022 ffbe48 fff2b0")
TEAL = ramp("061c1d 0c3835 17614f 2a9172 55c79a 9df0c4 e8fff2")
GOLD = ramp("2a1409 5b300d 9a5b12 d08f1b f4bd38 ffe173 fff9c8")
STEEL = ramp("101018 23222c 3d3b47 5e5b66 8b8789 bab4ad ece5d6")
SKY = ramp("16090f 280d13 431416 661f18 8f341d b9522a dc7f42 f4b56c")
INK = (12, 7, 11)

BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5]


def bayer(x, y):
    return (BAYER[(y & 3) * 4 + (x & 3)] + .5) / 16 - .5


def shade(rmp, v, x=0, y=0, dither=.45):
    """Pick a ramp colour for brightness v in 0..1 with ordered dithering."""
    i = int(v * (len(rmp) - 1) + .5 + bayer(x, y) * dither)
    return rmp[max(0, min(len(rmp) - 1, i))]


def clamp(v, a=0., b=1.):
    return a if v < a else b if v > b else v


def lerp(a, b, t):
    return a + (b - a) * t


# ---------------------------------------------------------------- noise
def rnd(x, y=0, seed=0):
    n = (x * 374761393 + y * 668265263 + seed * 2147483647 + 1013) & 0xffffffff
    n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff
    return ((n ^ (n >> 16)) & 0xffff) / 65535


def noise(x, y, seed=0, px=0, py=0):
    """Value noise. px / py make the lattice repeat, for seamless loops."""
    ix, iy = math.floor(x), math.floor(y)
    fx, fy = x - ix, y - iy
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    x1, y1 = ix + 1, iy + 1
    if px:
        ix, x1 = ix % px, x1 % px
    if py:
        iy, y1 = iy % py, y1 % py
    return lerp(lerp(rnd(ix, iy, seed), rnd(x1, iy, seed), fx),
                lerp(rnd(ix, y1, seed), rnd(x1, y1, seed), fx), fy)


def fbm(x, y, seed=0, px=0, py=0, octaves=4):
    v, a, t = 0, .5, 0
    for o in range(octaves):
        v += a * noise(x, y, seed + o * 17, px, py)
        t += a
        a *= .5
        x, y, px, py = x * 2, y * 2, px * 2, py * 2
    return v / t


# ---------------------------------------------------------------- image
class Img:
    def __init__(self, w, h, fill=(0, 0, 0, 0)):
        self.w, self.h = w, h
        self.p = [fill if len(fill) == 4 else fill + (255,)] * (w * h)

    def get(self, x, y):
        return self.p[y * self.w + x] if 0 <= x < self.w and 0 <= y < self.h else (0, 0, 0, 0)

    def set(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < self.w and 0 <= y < self.h:
            self.p[y * self.w + x] = c if len(c) == 4 else c + (255,)

    def rect(self, x, y, w, h, c):
        for j in range(int(h)):
            for i in range(int(w)):
                self.set(x + i, y + j, c)

    def line(self, x0, y0, x1, y1, c):
        n = int(max(abs(x1 - x0), abs(y1 - y0), 1))
        for i in range(n + 1):
            self.set(round(lerp(x0, x1, i / n)), round(lerp(y0, y1, i / n)), c)

    def blend(self, x, y, c):
        if not (0 <= x < self.w and 0 <= y < self.h) or c[3] == 0:
            return
        i = y * self.w + x
        if c[3] == 255:
            self.p[i] = c
            return
        d, a = self.p[i], c[3] / 255
        oa = a + d[3] / 255 * (1 - a)
        self.p[i] = tuple(int((c[k] * a + d[k] * d[3] / 255 * (1 - a)) / oa + .5) for k in range(3)) + (int(oa * 255 + .5),)

    def blit(self, s, x, y, w=0, h=0, flip=False, box=None):
        """Paste s at x, y, optionally nearest-neighbour scaled to w x h."""
        bx, by, bw, bh = box or (0, 0, s.w, s.h)
        w, h = int(w or bw), int(h or bh)
        x, y = int(x), int(y)
        cols = [(i, bx + (bw - 1 - i * bw // w if flip else i * bw // w)) for i in range(w) if 0 <= x + i < self.w]
        for j in range(max(0, -y), min(h, self.h - y)):
            row = (by + j * bh // h) * s.w
            for i, sx in cols:
                c = s.p[row + sx]
                if c[3]:
                    self.blend(x + i, y + j, c)

    def outline(self, c=INK, diagonal=False):
        """Wrap everything opaque in a one pixel outline."""
        add = []
        near = [(1, 0), (-1, 0), (0, 1), (0, -1)] + ([(1, 1), (-1, 1), (1, -1), (-1, -1)] if diagonal else [])
        for y in range(self.h):
            for x in range(self.w):
                if self.p[y * self.w + x][3] == 0 and any(self.get(x + a, y + b)[3] > 200 for a, b in near):
                    add.append((x, y))
        for x, y in add:
            self.set(x, y, c)
        return self

    def save(self, path):
        raw = bytearray()
        for y in range(self.h):
            raw.append(0)
            for c in self.p[y * self.w:(y + 1) * self.w]:
                raw += bytes(c)

        def chunk(tag, data):
            return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", self.w, self.h, 8, 6, 0, 0, 0))
                    + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))

    @staticmethod
    def load(path):
        """Minimal 8-bit PNG reader (RGB, RGBA, palette)."""
        with open(path, "rb") as f:
            d = f.read()
        i, data, pal, trns = 8, b"", None, b""
        while i < len(d):
            n, tag = struct.unpack(">I", d[i:i + 4])[0], d[i + 4:i + 8]
            body = d[i + 8:i + 8 + n]
            i += n + 12
            if tag == b"IHDR":
                w, h, depth, kind, _, _, lace = struct.unpack(">IIBBBBB", body)
            elif tag == b"PLTE":
                pal = body
            elif tag == b"tRNS":
                trns = body
            elif tag == b"IDAT":
                data += body
        if depth != 8 or lace or kind not in (2, 3, 6):
            raise ValueError("unsupported PNG: " + path)
        bpp = {2: 3, 3: 1, 6: 4}[kind]
        raw, stride, prev = zlib.decompress(data), w * bpp, bytearray(w * bpp)
        img = Img(w, h)
        for y in range(h):
            o = y * (stride + 1)
            ft, row = raw[o], bytearray(raw[o + 1:o + 1 + stride])
            for k in range(stride):
                a = row[k - bpp] if k >= bpp else 0
                b, c = prev[k], prev[k - bpp] if k >= bpp else 0
                if ft == 1:
                    q = a
                elif ft == 2:
                    q = b
                elif ft == 3:
                    q = (a + b) // 2
                elif ft == 4:
                    e = a + b - c
                    pa, pb, pc = abs(e - a), abs(e - b), abs(e - c)
                    q = a if pa <= pb and pa <= pc else b if pb <= pc else c
                else:
                    q = 0
                row[k] = (row[k] + q) & 255
            prev = row
            for x in range(w):
                if kind == 3:
                    t = row[x]
                    img.p[y * w + x] = tuple(pal[t * 3:t * 3 + 3]) + (trns[t] if t < len(trns) else 255,)
                else:
                    c = tuple(row[x * bpp:x * bpp + bpp])
                    img.p[y * w + x] = c if kind == 6 else c + (255,)
        return img


def sheet(rows, w, h):
    """rows of frames -> sheet laid out the way SpriteStateMachine expects."""
    out = Img(w * max(len(r) for r in rows), h * len(rows))
    for j, r in enumerate(rows):
        for i, f in enumerate(r):
            out.blit(f, i * w, j * h)
    return out


# ---------------------------------------------------------------- sculpting
LIGHT = (-.52, -.68, .52)


class Sculpt:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.z = [-1e9] * (w * h)
        self.v = [None] * (w * h)  # (ramp, brightness, part id, rim)
        self.part = 0

    def _put(self, x, y, z, n, rmp, bias):
        i = y * self.w + x
        if z <= self.z[i]:
            return
        self.z[i] = z
        d = n[0] * LIGHT[0] + n[1] * LIGHT[1] + n[2] * LIGHT[2]
        self.v[i] = (rmp, .17 + .78 * max(0, d) + bias, self.part, n[0] * .85 + n[1] * .5)

    def _span(self, x0, y0, x1, y1):
        for y in range(max(0, int(y0)), min(self.h, int(y1) + 2)):
            for x in range(max(0, int(x0)), min(self.w, int(x1) + 2)):
                yield x, y

    def ball(self, cx, cy, cz, rx, ry, rmp, rot=0, bias=0., rz=0):
        self.part += 1
        rz = rz or min(rx, ry)
        m, c, s = max(rx, ry), math.cos(rot), math.sin(rot)
        for x, y in self._span(cx - m, cy - m, cx + m, cy + m):
            dx, dy = x + .5 - cx, y + .5 - cy
            u, v = (dx * c + dy * s) / rx, (-dx * s + dy * c) / ry
            q = u * u + v * v
            if q < 1:
                k = math.sqrt(1 - q)
                self._put(x, y, cz + rz * k, (u * c - v * s, u * s + v * c, k), rmp, bias)

    def limb(self, a, b, r0, r1, rmp, bias=0.):
        """Tapered capsule between a and b, both (x, y, z)."""
        self.part += 1
        dx, dy = b[0] - a[0], b[1] - a[1]
        q, m = dx * dx + dy * dy or 1e-6, max(r0, r1)
        for x, y in self._span(min(a[0], b[0]) - m, min(a[1], b[1]) - m, max(a[0], b[0]) + m, max(a[1], b[1]) + m):
            px, py = x + .5, y + .5
            t = clamp(((px - a[0]) * dx + (py - a[1]) * dy) / q)
            ex, ey, r = px - a[0] - dx * t, py - a[1] - dy * t, lerp(r0, r1, t)
            d = ex * ex + ey * ey
            if d < r * r:
                k = math.sqrt(1 - d / (r * r))
                self._put(x, y, lerp(a[2], b[2], t) + r * k, (ex / r, ey / r, k), rmp, bias)

    def chain(self, pts, r0, r1, rmp, bias=0.):
        """Smooth tapered tube through a list of points."""
        n, keep = len(pts) - 1, self.part + 1
        for i in range(n):
            self.part = keep - 1
            self.limb(pts[i], pts[i + 1], lerp(r0, r1, i / n), lerp(r0, r1, (i + 1) / n), rmp, bias)

    def poly(self, pts, z, rmp, v=.5, grad=(0, 0)):
        """Flat facet with a fixed brightness and optional gradient."""
        self.part += 1
        xs, ys = [p[0] for p in pts], [p[1] for p in pts]
        cx, cy = sum(xs) / len(xs), sum(ys) / len(ys)
        for x, y in self._span(min(xs), min(ys), max(xs), max(ys)):
            if inside(pts, x + .5, y + .5):
                i = y * self.w + x
                if z > self.z[i]:
                    self.z[i] = z
                    self.v[i] = (rmp, v + (x - cx) * grad[0] + (y - cy) * grad[1], self.part, 0)

    def paint(self, cx, cy, rx, ry, rmp, v, rot=0):
        """Recolour whatever is already there, inside an ellipse."""
        c, s, m = math.cos(rot), math.sin(rot), max(rx, ry)
        for x, y in self._span(cx - m, cy - m, cx + m, cy + m):
            dx, dy = x + .5 - cx, y + .5 - cy
            if ((dx * c + dy * s) / rx) ** 2 + ((-dx * s + dy * c) / ry) ** 2 < 1:
                self.dot(x, y, rmp, v)

    def dot(self, x, y, rmp, v):
        x, y = int(x), int(y)
        if 0 <= x < self.w and 0 <= y < self.h and self.v[y * self.w + x]:
            i = y * self.w + x
            self.v[i] = (rmp, v, self.v[i][2], 0)

    def stroke(self, x0, y0, x1, y1, rmp, v):
        n = int(max(abs(x1 - x0), abs(y1 - y0), 1))
        for i in range(n + 1):
            self.dot(lerp(x0, x1, i / n), lerp(y0, y1, i / n), rmp, v)

    def render(self, rim=(196, 62, 30), outline=True, flash=None, dither=.45):
        out = Img(self.w, self.h)
        for y in range(self.h):
            for x in range(self.w):
                i = y * self.w + x
                c = self.v[i]
                if not c:
                    continue
                rmp, v, part, edge = c
                # crease: something in front of this pixel casts an ink line
                for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    if 0 <= x + a < self.w and 0 <= y + b < self.h:
                        o = self.v[i + a + b * self.w]
                        if o and o[2] != part and self.z[i + a + b * self.w] - self.z[i] > 2.2:
                            v -= .3
                            break
                if flash:
                    out.set(x, y, shade(flash, .35 + v * .8, x, y, dither))
                elif rim and edge > .80:
                    out.set(x, y, rim)
                else:
                    out.set(x, y, shade(rmp, v, x, y, dither))
        return out.outline() if outline else out


def inside(pts, x, y):
    r, j = False, len(pts) - 1
    for i in range(len(pts)):
        (xi, yi), (xj, yj) = pts[i], pts[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            r = not r
        j = i
    return r


# ---------------------------------------------------------------- fire
def flame(img, cx, base, w, h, t, seed=0, rmp=EMBER, lean=0., behind=False):
    """Looping flame. t in 0..1 is the position in the loop."""
    for y in range(int(base - h * 1.15), int(base) + 1):
        v = (base - y) / h
        for x in range(int(cx - w), int(cx + w) + 1):
            if not (0 <= x < img.w and 0 <= y < img.h):
                continue
            sway = (noise(x * .11 + 9, y * .11 + t * 6, seed, 0, 6) - .5) * 1.5 * v
            u = (x + .5 - cx - lean * h * v * v) / (w / 2) + sway
            body = math.sqrt(clamp(1 - v)) * clamp(.5 + v * 2.6, 0, 1)
            n = noise(x * .27, y * .2 + t * 8, seed + 5, 0, 8)
            q = body - abs(u) + (n - .55) * 1.25 * clamp(v * 1.7)
            if q <= .04:
                continue
            i = min(6, int(1.6 + q * 5.4 * (1.05 - v * .62)))
            if not (behind and img.get(x, y)[3]):
                img.set(x, y, rmp[i])


# ---------------------------------------------------------------- lettering
# Strokes for a broad-nib pen held at 45 degrees, which is what makes blackletter.
GLYPHS = {
    "0": [[(6, 2), (3, 5), (3, 12), (6, 15), (9, 12), (9, 5), (6, 2)]],
    "1": [[(3, 5), (6, 2), (6, 14)], [(4, 14), (6, 15), (8, 14)]],
    "2": [[(3, 5), (5, 2), (9, 5), (8, 8), (3, 14)], [(3, 14), (5, 13), (8, 15), (10, 13)]],
    "3": [[(3, 4), (5, 2), (9, 4), (6, 8), (9, 11), (8, 14), (6, 15), (3, 13)]],
    "4": [[(6, 2), (3, 10), (10, 10)], [(8, 6), (8, 15)]],
    "5": [[(9, 2), (4, 3), (4, 7), (7, 7), (9, 10), (8, 14), (6, 15), (3, 13)]],
    "6": [[(8, 2), (3, 6), (3, 12), (6, 15), (9, 12), (8, 8), (4, 9)]],
    "7": [[(3, 4), (5, 2), (8, 4), (10, 2), (6, 9), (5, 15)]],
    "8": [[(6, 1), (3, 4), (6, 8), (10, 4), (6, 1)], [(6, 8), (2, 12), (6, 16), (10, 12), (6, 8)]],
    "9": [[(8, 9), (4, 9), (3, 5), (6, 2), (9, 5), (9, 11), (4, 15)]],
    ",": [[(5, 14), (6, 15), (4, 18)]],
    "x": [[(3, 9), (9, 15)], [(9, 9), (3, 15)]],
}


def glyph(ch, rmp, dim=0.):
    """One 14 x 20 blackletter character."""
    im = Img(14, 20)
    nib = (0, 1) if ch == "8" else (-1, 0, 1)  # thinner pen keeps the counters open
    for path in GLYPHS[ch]:
        for (x0, y0), (x1, y1) in zip(path, path[1:]):
            for s in range(25):
                x, y = lerp(x0, x1, s / 24), lerp(y0, y1, s / 24)
                for k in nib:
                    gx, gy = round(x + k * .8), round(y - k * .8)
                    im.set(gx, gy, shade(rmp, .95 - gy / 34 - dim, gx, gy, .3))
    return im.outline()


CAPS = {
    "P": "11110 1..11 1..11 1111. 1.... 1.... 11...", "E": "11111 1...1 1.... 111.. 1.... 1...1 11111",
    "R": "11110 1..11 1..11 1111. 1.1.. 1..1. 11.11", "F": "11111 1...1 1.... 111.. 1.... 1.... 11...",
    "C": ".1111 11..1 1.... 1.... 1.... 11..1 .1111", "T": "11111 1.1.1 ..1.. ..1.. ..1.. ..1.. .111.",
    "G": ".1111 11..1 1.... 1.111 1...1 11..1 .1111", "O": ".111. 11.11 1...1 1...1 1...1 11.11 .111.",
    "D": "1111. 1..11 1...1 1...1 1...1 1..11 1111.", "M": "11.11 11.11 1.1.1 1.1.1 1...1 1...1 11.11",
    "I": ".111. ..1.. ..1.. ..1.. ..1.. ..1.. .111.", "S": ".1111 1...1 11... .111. ...11 1...1 1111.",
}


def label(text, rmp, wings=True):
    """Judgement text (96 x 16), optionally with the thorned side marks."""
    im = Img(96, 16)
    x = 48 - (len(text) * 7 - 1) // 2
    for ch in text:
        for j, row in enumerate(CAPS[ch].split()):
            for i, c in enumerate(row):
                if c == "1":
                    im.set(x + i, 4 + j, shade(rmp, .95 - j * .07, 0, 0, 0))
        x += 7
    if wings:
        e = (len(text) * 7) // 2 + 5
        for s in (-1, 1):
            tip = 48 + s * (e + 8)
            for a in (-1, 1):
                im.line(tip, 7, tip - s * 6, 7 + a * 4, rmp[4])
            im.line(tip, 7, tip + s * 5, 7, rmp[3])
    return im.outline()
