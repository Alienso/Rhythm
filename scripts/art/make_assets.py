"""Generates the inferno art set into resource/texture.

    python scripts/art/make_assets.py              everything
    python scripts/art/make_assets.py husk tiles   only some groups
    python scripts/art/make_assets.py --out DIR    write somewhere else
"""
import math
import os
import sys
from concurrent.futures import ProcessPoolExecutor

from pix import *

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "resource", "texture")
TAU = math.tau


def save(img, out, name):
    path = os.path.join(out, name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path)


# ================================================================ skull
def skull(s, x, y, k=1., rot=0., jaw=0., z=0., horns=1., eye=EMBER, glow=1., bone=BONE):
    """Horned skull in three-quarter view, facing left. k=1 is ~24px wide."""
    c, n = math.cos(rot) * k, math.sin(rot) * k

    def P(a, b, d=0.):
        return x + a * c - b * n, y + a * n + b * c, z + d * k

    def ball(a, b, d, rx, ry, r=bone, bias=0., ro=0.):
        s.ball(*P(a, b, d), rx * k, ry * k, r, rot + ro, bias)

    if horns:
        s.chain([P(-5, -8, -6), P(-9, -13, -6), P(-10, -18, -6), P(-7, -22, -6)], 2.4 * k * horns, .5, HORN, -.12)
        s.chain([P(3, -8, 6), P(9, -12, 8), P(13, -17, 8), P(13, -23, 8), P(10, -27, 8)], 3.5 * k * horns, .5, HORN, .06)
    # jaw first so the upper teeth sit in front of it
    j = 1.5 + jaw * 5
    s.limb(P(3, 6 + j * .4, -7), P(-6, 7 + j * .6, -7), (2.4 + j * .5) * k, (2 + j * .5) * k, FLESH, -.9)  # inside of the mouth
    s.chain([P(4, 4, 1), P(2, 9 + j * .5, 2), P(-8, 10 + j, 2)], 2.8 * k, 2.1 * k, bone, -.12)
    ball(2, -2, 0, 10.5, 9.6)
    ball(-5, 3, 3, 6, 5)
    ball(-8, 6, 4, 3.6, 3)
    ball(-4, -3.6, 6, 6.8, 2.1, bone, .1, .12)
    s.paint(*P(-4.4, .4)[:2], 3.5 * k, 3.1 * k, bone, 0, rot)
    s.paint(*P(-11, .6)[:2], 1.5 * k, 2.4 * k, bone, 0, rot)
    s.paint(*P(-10, 4.8)[:2], 1.1 * k, 1.6 * k, bone, .05, rot)
    if glow > 0:
        s.paint(*P(-4.8, .8)[:2], 2.2 * k, 2 * k, eye, .55 * glow, rot)
        s.paint(*P(-5.2, .8)[:2], 1.2 * k, 1.1 * k, eye, .98 * glow, rot)
        s.paint(*P(-11, .8)[:2], .9 * k, 1.4 * k, eye, .8 * glow, rot)
    for i in range(int(9 * k)):
        a = -10.5 + i / k
        tx, ty = P(a, 8.4)[:2]
        s.dot(tx, ty, bone, .95 if i % 2 == 0 else .05)
        s.dot(tx, ty + 1, bone, .7 if i % 2 == 0 else 0)
    # crack over the temple
    s.stroke(*P(4, -9)[:2], *P(3, -5)[:2], bone, .1)
    s.stroke(*P(3, -5)[:2], *P(6, -3)[:2], bone, .1)


def ash(img, amount, seed=3):
    """Burn an image away; the edge of the hole glows."""
    if amount <= 0:
        return img
    out = Img(img.w, img.h)
    for y in range(img.h):
        for x in range(img.w):
            c = img.get(x, y)
            if c[3]:
                q = noise(x * .22, y * .22, seed) * .75 + rnd(x, y, seed) * .25 - amount
                if q > .1:
                    out.set(x, y, c)
                elif q > .05:
                    out.set(x, y, EMBER[3])
                elif q > 0:
                    out.set(x, y, EMBER[5])
    return out


def sparks(img, cx, cy, spread, n, t, seed):
    for i in range(n):
        a, p = rnd(i, 1, seed) * TAU, (rnd(i, 2, seed) + t) % 1
        x = cx + math.cos(a) * spread * p + math.sin(p * 9 + i) * 1.5
        y = cy + math.sin(a) * spread * .5 * p - p * p * spread * .9
        img.set(x, y, EMBER[max(2, 6 - int(p * 5))])


# ================================================================ enemies
# Rows match the engine: 0 idle, 1 death, 2 move (AiTaskWalkToPlayer), 3 hurt, 4 attack
def cinder_frame(t, bob=0., rot=0., jaw=.15, dx=0., heat=1., lean=.35, flash=None, burn=0., drop=0.):
    im, s = Img(64, 64), Sculpt(64, 64)
    x, y = 29 + dx, 39 + bob + drop
    skull(s, x, y, 1, rot, jaw)
    body = s.render(flash=flash)
    if heat > 0:
        flame(im, x + 5, y + 4, 31 * heat, 37 * heat, t, 2, lean=lean)
        flame(im, x + 11, y + 8, 18 * heat, 26 * heat, (t + .4) % 1, 7, lean=lean + .25)
    im.blit(ash(body, burn), 0, 0)
    if heat > 0:  # licks curling over the brow
        flame(im, x + 6, y - 5, 9 * heat, 12 * heat, (t + .2) % 1, 11, lean=lean)
    if jaw > .4 and heat > 0 and not flash:
        flame(im, x - 6, y + 13, 6, 6, t, 4, lean=-.4)
    return im


def cinder(out):
    rows = [[cinder_frame(i / 6, math.sin(i / 6 * TAU) * 1.6, math.sin(i / 6 * TAU) * .05) for i in range(6)]]
    death = []
    for i in range(6):
        p = i / 5
        f = cinder_frame(p, 0, -.25 - p * .9, .3 + p * .7, 0, max(0, 1 - p * 1.5), .2, EMBER if i == 0 else None,
                         clamp((p - .35) * 1.35), p * p * 12)
        sparks(f, 32, 38, 26, 6 + i * 4, p * .8, 5)
        death.append(f)
    rows.append(death)
    rows.append([cinder_frame(i / 6, math.sin(i / 6 * TAU) * 1.2, -.16, .25, -1, 1.05, .95) for i in range(6)])
    rows.append([cinder_frame(0, -1, .35, .5, 4, .8, .8, EMBER), cinder_frame(.3, 0, .22, .35, 2, .9, .6)])
    bite = [(3, .30, .1), (5, .42, .3), (1, .1, .9), (-6, -.22, 1.1), (-5, -.1, .2), (-1, 0, .15)]
    rows.append([cinder_frame(i / 6, 0, r, j, d, 1.1 if i in (2, 3) else 1, .5) for i, (d, r, j) in enumerate(bite)])
    save(sheet(rows, 64, 64), out, "entity/CinderSkull.png")


def bend(a, b, l1, l2, side):
    """Two-bone IK: position of the knee or elbow."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    d = clamp(math.hypot(dx, dy), .01, l1 + l2 - .01)
    m = (l1 * l1 - l2 * l2 + d * d) / (2 * d)
    h = math.sqrt(max(0, l1 * l1 - m * m)) * side
    return a[0] + dx / d * m - dy / d * h, a[1] + dy / d * m + dx / d * h


REST = dict(pel=(36, 40), chest=(31, 28), head=(20, 21), rot=0., jaw=.1, fl=(30, 60), fr=(42, 60), hl=(18, 44), hr=(33, 47))


def pose(**k):
    p = dict(REST)
    p.update(k)
    return p


def mix(a, b, t):
    return {k: tuple(lerp(u, v, t) for u, v in zip(a[k], b[k])) if isinstance(a[k], tuple) else lerp(a[k], b[k], t) for k in a}


def husk_frame(p, t=0., flash=None, burn=0., core=1.):
    s = Sculpt(80, 64)
    ox = 8
    P = {k: (v[0] + ox, v[1]) if isinstance(v, tuple) else v for k, v in p.items()}
    pel, ch = P["pel"], P["chest"]

    def leg(foot, z, bias):
        hip, ank = (pel[0], pel[1] + 1, z), (foot[0] + 3, foot[1] - 6, z)
        kn = bend(hip, ank, 10, 10, 1)
        kn = (kn[0], kn[1], z + 1)
        s.limb(hip, kn, 4.4, 3, FLESH, bias)
        s.limb(kn, ank, 2.8, 1.6, FLESH, bias)
        s.limb(ank, (foot[0], foot[1], z), 1.8, 1.7, HORN, bias)
        s.limb((foot[0], foot[1], z), (foot[0] - 5, foot[1] + 1, z), 1.8, .7, HORN, bias + .1)

    def arm(hand, z, bias):
        sh = (ch[0] + (2 if z > 0 else -3), ch[1] - 3, z)
        el = bend(sh, hand, 11, 11, -1)
        el = (el[0], el[1], z + 1)
        s.ball(sh[0], sh[1], z, 4.2, 3.8, FLESH, 0, bias)
        s.limb(sh, el, 3, 2.2, FLESH, bias)
        s.limb(el, (hand[0], hand[1], z + 2), 2.6, 1.8, FLESH, bias)
        s.limb((lerp(el[0], hand[0], .55), lerp(el[1], hand[1], .55), z + 2.6), (hand[0], hand[1], z + 2.6), 2.8, 2.4, IRON, bias)
        a = math.atan2(hand[1] - el[1], hand[0] - el[0])
        for k in (-.55, 0, .55):
            c0 = (hand[0] + math.cos(a + k) * 2, hand[1] + math.sin(a + k) * 2, z + 3)
            s.limb(c0, (hand[0] + math.cos(a + k * .8) * 7.5, hand[1] + math.sin(a + k * .8) * 7.5, z + 3), 1.2, .5, BONE, bias)

    leg(P["fr"], -9, -.16)
    arm(P["hr"], -9, -.16)
    # torso: hunched, with the ribcage split around a burning core
    mid = (lerp(ch[0], pel[0], .55) + 1, lerp(ch[1], pel[1], .55), 0)
    s.limb((ch[0], ch[1], 0), mid, 8.4, 5, FLESH)
    s.limb(mid, (pel[0], pel[1], 0), 5, 5, FLESH)
    for i in range(4):  # spines down the back
        q = i / 3
        bx, by = lerp(ch[0] + 5, pel[0] + 4, q), lerp(ch[1] - 5, pel[1] - 3, q)
        s.limb((bx, by, 1), (bx + 5 - i * .6, by - 4 + i * .6, 1), 1.7, .5, HORN, .1)
    s.paint(ch[0] - 1, ch[1] + 2.5, 5.2, 5.8, FLESH, .04)
    if core > 0:
        s.paint(ch[0] - 1.5, ch[1] + 2.5, 3.6, 4.2, EMBER, .5 * core)
        s.paint(ch[0] - 1.5, ch[1] + 2.5, 2., 2.5, EMBER, .95 * core)
    for i in range(4):
        ry = ch[1] - 2 + i * 3
        s.stroke(ch[0] - 7.5, ry - .5, ch[0] - 2, ry + 1, BONE, .82 - i * .08)
        s.stroke(ch[0] - 1, ry + 1, ch[0] + 4, ry - 1, BONE, .62 - i * .08)
    s.limb((pel[0] - 5, pel[1] + 1, 5), (pel[0] + 5, pel[1], 5), 2, 2, IRON)  # belt
    s.poly([(pel[0] - 5, pel[1] + 2), (pel[0] + 1, pel[1] + 2), (pel[0] - 1, pel[1] + 13), (pel[0] - 4, pel[1] + 10)], 7, FLESH, .28, (0, -.02))
    leg(P["fl"], 6, 0)
    s.limb((ch[0] - 3, ch[1] - 4, 2), (P["head"][0] + 4, P["head"][1] + 2, 3), 3.6, 3, FLESH)
    skull(s, P["head"][0], P["head"][1], .66, P["rot"], P["jaw"], 8, .9, glow=core)
    arm(P["hl"], 12, .03)
    return ash(s.render(flash=flash), burn, 8)


def slash(img, cx, cy, r, start, span, w, rmp=EMBER):
    """Crescent swipe trail from angle start, sweeping by span (signed)."""
    for y in range(img.h):
        for x in range(img.w):
            dx, dy = x - cx, y - cy
            q = ((math.atan2(dy, dx) - start) * (1 if span > 0 else -1)) % TAU / abs(span)  # 0 at the tail, 1 at the tip
            if 0 < q < 1:
                e = abs(math.hypot(dx, dy) - r) / (w * q * min(1, (1 - q) * 6) + .01)
                if e < 1:
                    img.set(x, y, rmp[min(6, int(6.9 - e * 3 - (1 - q) * 2.5))])


def husk(out):
    idle = []
    for i in range(6):
        b = math.sin(i / 6 * TAU)
        idle.append(husk_frame(pose(chest=(31, 28 + b), head=(20, 21.4 + b * 1.3), hl=(18, 44 + b), hr=(33, 47 + b * .7)), core=.86 + b * .14))
    walk = []
    for i in range(8):
        a = i / 8 * TAU
        c, n = math.cos(a), math.sin(a)
        b = abs(c) * 1.8
        walk.append(husk_frame(pose(
            pel=(35, 39.5 + b), chest=(29, 28 + b), head=(17.5, 22 + b * .7 + n * .5), rot=-.08,
            fl=(34 + c * 10, 60 - max(0, -n) * 7), fr=(37 - c * 10, 60 - max(0, n) * 7),
            hl=(19 - c * 7, 43 + n), hr=(33 + c * 7, 45 - n))))
    hit = pose(chest=(35, 28), head=(27, 20), rot=.4, jaw=.9, hl=(24, 40), hr=(40, 42))
    wind = pose(pel=(38, 41), chest=(36, 30), head=(26, 23), rot=.1, jaw=.4, hl=(47, 13), hr=(30, 44), fl=(28, 60), fr=(46, 60))
    strike = pose(pel=(31, 42), chest=(23, 32), head=(12, 28), rot=-.2, jaw=1., hl=(6, 46), hr=(36, 42), fl=(20, 60), fr=(44, 60))
    attack = []
    for q in (.45, 1.):
        attack.append(husk_frame(mix(REST, wind, q)))
    f = husk_frame(mix(wind, strike, .7))
    slash(f, 38, 36, 29, math.pi * 1.62, math.pi * -.64, 5)
    attack.append(f)
    f = husk_frame(strike)
    slash(f, 38, 36, 30, math.pi * 1.36, math.pi * -.52, 4)
    attack.append(f)
    attack += [husk_frame(mix(strike, REST, .35)), husk_frame(mix(strike, REST, .75))]
    kneel = pose(pel=(38, 49), chest=(32, 40), head=(22, 36), rot=-.3, jaw=.8, hl=(18, 56), hr=(36, 56), fl=(30, 60), fr=(49, 60))
    flat = pose(pel=(44, 57), chest=(30, 56), head=(15, 55), rot=-.75, jaw=.6, hl=(9, 60), hr=(24, 60), fl=(55, 60), fr=(60, 59))
    death = [husk_frame(hit, flash=EMBER), husk_frame(mix(hit, kneel, .6), core=.9), husk_frame(kneel, core=.7),
             husk_frame(mix(kneel, flat, .6), core=.5), husk_frame(flat, core=.35),
             husk_frame(flat, core=.2, burn=.28), husk_frame(flat, core=0, burn=.45), husk_frame(flat, core=0, burn=.62)]
    for i, f in enumerate(death):
        sparks(f, 38, lerp(30, 54, clamp(i / 4)), 20, 4 + i * 2, i / 9, 9)
    save(sheet([idle, death, walk, [husk_frame(hit, flash=EMBER), husk_frame(mix(hit, REST, .5))], attack], 80, 64), out, "entity/Husk.png")


# ================================================================ player
# Drop-in for Biker.png: 48x48 frames facing right, rows in PlayerStates order
COAT = ramp("100d18 201b2c 362d45 54476a 7a6a8c a896ae dccdd2")
STAND = dict(pel=(23, 33.2), chest=(23.5, 25.8), head=(25.2, 18), rot=0., fl=(20, 46), fr=(27, 46), hl=(20, 35), hr=(28.5, 34.5), wind=(-1., .55))


def stance(base=None, **k):
    p = dict(base or STAND)
    p.update(k)
    return p


def hero_frame(p, t=0., flash=None, spin=0., arms=True):
    s = Sculpt(48, 48)
    P = dict(p)
    if spin:
        c, n = math.cos(spin), math.sin(spin)
        for k in ("pel", "chest", "head", "fl", "fr", "hl", "hr"):
            dx, dy = P[k][0] - 24, P[k][1] - 29
            P[k] = (24 + dx * c - dy * n, 29 + dx * n + dy * c)
    rot = P["rot"] + spin
    c, n = math.cos(rot), math.sin(rot)
    pel, ch, hd = P["pel"], P["chest"], P["head"]

    def H(a, b, z=0.):  # head space
        return hd[0] + a * c - b * n, hd[1] + a * n + b * c, z

    def leg(foot, z, bias):
        hip, ank = (pel[0], pel[1], z), (foot[0] - c * .5, foot[1] - 1.5, z)
        kn = bend(hip, ank, 6.4, 6.4, -1)
        s.limb(hip, (kn[0], kn[1], z), 2.7, 2.1, COAT, bias)
        s.limb((kn[0], kn[1], z + .5), ank, 2.2, 1.7, IRON, bias)
        a = math.atan2(foot[1] - 1.5 - kn[1], foot[0] - kn[0]) - math.pi / 2
        s.limb(ank, (ank[0] + math.cos(a) * 3.2, ank[1] + math.sin(a) * 3.2 + .5, z), 1.6, 1.2, HORN, bias)

    def arm(hand, z, bias):
        k = -1.5 if z > 0 else 1.5
        sh = (ch[0] + k, ch[1] - 2.5, z)
        el = bend(sh, hand, 6, 6, 1)
        s.limb(sh, (el[0], el[1], z), 2.1, 1.7, COAT, bias)
        s.limb((el[0], el[1], z + .5), (hand[0], hand[1], z + .5), 1.7, 1.4, COAT, bias)
        s.ball(hand[0], hand[1], z + 1.5, 1.8, 1.8, HORN, 0, bias + .15)
        if z > 0:
            s.ball(sh[0] - .4, sh[1] - .6, z + 2, 3, 2.4, STEEL, -.35, .06)

    wx, wy = P["wind"]
    neck = H(-3, 4)
    for k in (1, 0):  # two scarf tails
        pts = []
        for i in range(6):
            v = i / 5
            wave = math.sin(t * TAU - v * 4.2 + k * 1.6) * 2.3 * v
            pts.append((neck[0] + wx * v * (13 - k * 3), neck[1] + wy * v * 10 + wave + k * 2.5 * v, -12 - k))
        s.chain(pts, 1.9, .8, TEAL, -.06 - k * .2)
    sway = math.sin(t * TAU) * 1.1
    back = clamp(-wx, 0, 1.4)
    # coat skirt hangs behind the legs
    s.poly([(ch[0] - 4, ch[1] + 3), (ch[0] + 3, ch[1] + 4), (pel[0] + 3, pel[1] + 5), (pel[0] - 4 - back * 3 + sway, pel[1] + 9.5 - back * 1.5),
            (pel[0] - 6 - back * 3 + sway, pel[1] + 5 - back * 1.5)], -9, COAT, .3, (-.03, -.015))
    if arms:
        arm(P["hr"], -6, -.14)
    leg(P["fr"], -5, -.14)
    leg(P["fl"], 3, .02)
    s.limb((ch[0], ch[1], 0), (pel[0], pel[1], 0), 4.8, 3.5, COAT, -.06)
    s.stroke(ch[0] + 2, ch[1] - 1, pel[0] + 1.5, pel[1] + 2, COAT, .06)  # open front of the coat
    s.stroke(ch[0] + 3, ch[1] - 1, pel[0] + 2.5, pel[1] + 2, COAT, .06)
    s.limb((pel[0] - 2.6, pel[1] - 1.2, 3), (pel[0] + 2.6, pel[1] - 1.4, 3), 1.2, 1.2, HORN, .15)
    s.dot(pel[0] + 2, pel[1] - 1, GOLD, .8)
    s.stroke(ch[0] - 1, ch[1] - 2, pel[0] + 2, pel[1] - 3, HORN, .65)  # bandolier
    # peaked hood around a black void, burning eyes, bone jaw guard
    s.ball(*H(-.6, 0, 5), 6, 6.2, COAT, rot, .04)
    s.chain([H(-2.5, -3.5, 4), H(-6, -5.5, 3), H(-9, -4.6, 3)], 3, .8, COAT, .02)
    s.limb(H(1.4, -5.2, 7), H(4.6, -3.2, 8), 1.7, 1.2, COAT, .16)  # brim
    x, y, _ = H(2.4, .6)
    s.paint(x, y, 3.5, 4.4, COAT, 0, rot)
    s.limb(H(1.6, 4, 9), H(4.8, 3.6, 9), 1.9, 1.5, BONE, .16)
    for a in (1.5, 3.5, 5.5):
        x, y, _ = H(a, 4)
        s.dot(x, y, BONE, .05)
    for a, b, v in ((.8, -.8, .7), (1.8, -.2, 1), (4.3, -.2, 1), (5.3, -.8, .7)):
        x, y, _ = H(a, b)
        s.dot(x, y, TEAL, v)
    s.limb(H(-3.6, 5, 7), H(2.4, 6.8, 8), 1.9, 1.5, TEAL, 0)  # scarf wrapped at the throat
    if arms:
        arm(P["hl"], 7, -.02)
    return s.render(rim=None, flash=flash)


def hero(out):
    F, A = hero_frame, stance
    lean = dict(chest=(25, 27), head=(28, 19.5), rot=.08, wind=(-1.2, .15))
    # 0 punch
    cock = A(chest=(22, 27), head=(24, 19), hl=(17, 28), hr=(29, 27), fl=(18, 46), fr=(29, 46))
    jab = A(A(**lean), pel=(24, 35), hl=(38, 25.5), hr=(24, 29), fl=(17, 46), fr=(31, 46))
    punch = [F(mix(STAND, cock, .6), 0), F(cock, .15), F(cock, .3), F(mix(cock, jab, .6), .45), F(jab, .6), F(mix(jab, STAND, .6), .8)]
    # 1 whip: a sweep of soulfire
    lift = A(chest=(22, 26), head=(24, 18), rot=-.1, hl=(15, 17), hr=(29, 30), fl=(18, 46), fr=(29, 46))
    sweep = A(A(**lean), pel=(24, 35.5), hl=(36, 34), hr=(20, 30), fl=(16, 46), fr=(32, 46))
    whip = [F(mix(STAND, lift, q), i / 8) for i, q in enumerate((.25, .6, .9, 1.))]
    for q, (st, sp, r, w), tt in ((.55, (-2.5, 2.1, 17, 3.4), .5), (1., (-1.7, 2.1, 19, 3.6), .6), (1., (-.7, 1.4, 20, 2.2), .72)):
        f = F(mix(lift, sweep, q), tt)
        slash(f, 26, 30, r, st, sp, w, TEAL)
        whip.append(f)
    whip.append(F(mix(sweep, STAND, .6), .88))
    # 2 death, falls onto its back and stays there
    hit = A(chest=(21, 27), head=(20, 19), rot=-.35, hl=(27, 24), hr=(31, 27), fl=(21, 46), fr=(29, 45), wind=(1., .2))
    buckle = A(pel=(23, 39.5), chest=(19, 33), head=(16, 26), rot=-.6, hl=(23, 38), hr=(27, 36), fl=(27, 46), fr=(32, 46), wind=(.8, -.5))
    flat = A(pel=(27, 43), chest=(19, 43), head=(11, 42), rot=-1.45, hl=(22, 45.5), hr=(17, 45.5), fl=(39, 46), fr=(41, 45), wind=(-.5, .15))
    death = [F(hit, 0, TEAL), F(hit, .15), F(mix(hit, buckle, .7), .3), F(mix(buckle, flat, .45), .45), F(mix(buckle, flat, .85), .6), F(flat, .7)]
    # 3 jump, 4 double jump
    rise = A(pel=(23, 33), chest=(25, 25.5), head=(28, 17.5), rot=-.06, fl=(17, 44), fr=(28, 40), hl=(18, 31), hr=(33, 22), wind=(-.9, 1.))
    peak = A(pel=(23, 32), chest=(24.5, 25), head=(27, 17), fl=(20, 41), fr=(29, 40), hl=(16, 26), hr=(33, 26), wind=(-1., .1))
    fall = A(pel=(23, 33), chest=(24, 26), head=(26.5, 18.5), rot=.12, fl=(19, 45), fr=(29, 43), hl=(15, 21), hr=(33, 21), wind=(-.8, -.95))
    jump = [F(rise, 0), F(mix(rise, peak, .6), .25), F(peak, .5), F(fall, .75)]
    tuck = A(pel=(22, 32), chest=(24, 26), head=(26.5, 20), rot=.35, fl=(25, 40), fr=(27, 39), hl=(28, 34), hr=(29, 33), wind=(-.8, .1))
    dbl = [F(mix(peak, tuck, .5), 0)] + [F(tuck, i / 6, spin=i * TAU / 5) for i in range(1, 5)] + [F(fall, .85)]
    # 5 hurt, 6 idle, 7 kick
    hurt = [F(hit, 0, TEAL), F(mix(hit, STAND, .35), .3)]
    idle = [F(A(chest=(23.5, 25.8 + b), head=(25.2, 18 + b * 1.25), hl=(20, 35 + b), hr=(28.5, 34.5 + b)), i / 4) for i, b in enumerate((0, .5, 1., .5))]
    chamber = A(pel=(22, 34), chest=(21, 26.5), head=(23, 18.5), rot=-.05, fl=(19, 46), fr=(27, 38), hl=(17, 31), hr=(27, 27))
    boot = A(chamber, chest=(19.5, 27), head=(20.5, 19), rot=-.15, fr=(36, 31), hl=(14, 31), hr=(26, 26))
    kick = [F(mix(STAND, chamber, .5), 0), F(chamber, .15), F(mix(chamber, boot, .5), .3), F(boot, .45), F(boot, .6), F(mix(boot, STAND, .6), .8)]
    # 8 run
    run = []
    for i in range(6):
        a = i / 6 * TAU
        co, si = math.cos(a), math.sin(a)
        b = abs(si) * -1.6
        run.append(F(A(A(**lean), pel=(23, 35.2 + b), chest=(25.5, 27.6 + b), head=(28.5, 20 + b), rot=.1,
                       fl=(23 + co * 9, 46 - max(0, -si) * 7), fr=(23 - co * 9, 46 - max(0, si) * 7),
                       hl=(24 - co * 7, 33 + b - abs(co)), hr=(27 + co * 7, 32 + b - abs(co)), wind=(-1.3, .1)), i / 6))
    save(sheet([punch, whip, death, jump, dbl, hurt, idle, kick, run], 48, 48), out, "character/Penitent/Penitent.png")


# ================================================================ layered player
# Same hero, but idle / run / jump have no arms: those are drawn with the held weapon.
# Everything here shares one pixel size, so layers line up when drawn at matching scales.
def layered(out):
    lean = dict(chest=(25, 27), head=(28, 19.5), rot=.08, wind=(-1.2, .15))
    anchors = {}

    def bare(name, poses):
        anchors[name] = [(round(p["chest"][0] - 1.5), round(p["chest"][1] - 2.5)) for p, _ in poses]
        return [hero_frame(p, t, arms=False) for p, t in poses]

    old = Img.load(os.path.join(out, "character/Penitent/Penitent.png"))

    def keep(row, n):
        fs = []
        for i in range(n):
            f = Img(48, 48)
            f.blit(old, 0, 0, box=(i * 48, row * 48, 48, 48))
            fs.append(f)
        return fs

    # lowest point first, so the dip lands on the beat
    idle = bare("idle", [(stance(chest=(23.5, 25.8 + b), head=(25.2, 18 + b * 1.25)), i / 4) for i, b in enumerate((1.2, .6, 0, .6))])
    rise = stance(pel=(23, 33), chest=(25, 25.5), head=(28, 17.5), rot=-.06, fl=(17, 44), fr=(28, 40), wind=(-.9, 1.))
    peak = stance(pel=(23, 32), chest=(24.5, 25), head=(27, 17), fl=(20, 41), fr=(29, 40), wind=(-1., .1))
    fall = stance(pel=(23, 33), chest=(24, 26), head=(26.5, 18.5), rot=.12, fl=(19, 45), fr=(29, 43), wind=(-.8, -.95))
    jump = bare("jump", [(rise, 0), (mix(rise, peak, .6), .25), (peak, .5), (fall, .75)])
    run = []
    for i in range(6):
        a = i / 6 * TAU
        co, si = math.cos(a), math.sin(a)
        b = abs(si) * -1.6
        run.append((stance(pel=(23, 35.2 + b), chest=(24.5, 27.4 + b), head=(26.8, 19.6 + b), rot=.05,
                           fl=(23 + co * 9, 46 - max(0, -si) * 7), fr=(23 - co * 9, 46 - max(0, si) * 7), wind=(-1.3, .1)), i / 6))
    run = bare("run", run)

    # dash: thrown forward, scarf streaming
    dive = stance(pel=(20, 35), chest=(26.5, 30.5), head=(31.5, 25), rot=.45, fl=(8, 44), fr=(15, 46), hl=(17, 31), hr=(37, 35), wind=(-1.5, -.25))
    dash = [hero_frame(mix(STAND, dive, .55), 0), hero_frame(dive, .3), hero_frame(dive, .7)]

    # slash: body with arms here, blade and trail on their own sheet
    lift = stance(chest=(21.5, 26), head=(23.5, 18), rot=-.12, hl=(14, 18), hr=(30, 29), fl=(18, 46), fr=(29, 46))
    sweep = stance(pel=(25, 35.5), chest=(26.5, 27.5), head=(29.5, 20), rot=.12, hl=(37, 29), hr=(20, 31), fl=(16, 46), fr=(33, 46), wind=(-1.3, .1))
    low = stance(sweep, chest=(27, 28.5), head=(30.5, 21.5), hl=(34, 37), hr=(18, 29))
    cuts = [(mix(STAND, lift, .6), -1.9, None), (lift, -2.5, None), (stance(mix(lift, sweep, .55), hl=(29, 18)), -1.05, (-2.6, 1.5, 7)),
            (sweep, .1, (-2.3, 2.5, 9)), (low, .95, (-1.3, 2.3, 7)), (mix(low, STAND, .3), 1.1, (-.1, 1.2, 3)), (mix(low, STAND, .75), 1.3, None)]
    body, blade = [], []
    for i, (p, ang, arc) in enumerate(cuts):
        body.append(hero_frame(p, i / 7))
        im = Img(96, 96)
        if arc:
            slash(im, 49, 51, 33, arc[0], arc[1], arc[2], TEAL)
        s = Sculpt(96, 96)
        hx, hy, c, n = p["hl"][0] + 24, p["hl"][1] + 24, math.cos(ang), math.sin(ang)

        def B(a, b):  # along the blade, across it
            return hx + a * c - b * n, hy + a * n + b * c

        s.limb((*B(-3, 0), 1), (*B(3, 0), 1), 1.1, 1.1, HORN, .1)
        s.limb((*B(3, -3), 3), (*B(3, 3), 3), 1.3, 1.3, BONE, .1)
        s.poly([B(4, -2.2), B(9, -2.6), B(20, -4), B(27, .8), B(20, 2.6), B(4, 2)], 2, STEEL, .72)
        s.stroke(*B(5, 1.2), *B(23, 1.4), TEAL, .85)
        s.stroke(*B(6, -1), *B(18, -1.6), STEEL, .3)
        im.blit(s.render(rim=None), 0, 0)
        blade.append(im)

    save(sheet([keep(0, 6), keep(1, 8), keep(2, 6), jump, keep(4, 6), keep(5, 2), idle, keep(7, 6), run, body, dash], 48, 48), out, "character/Penitent/Penitent_layered.png")
    save(sheet([blade], 96, 96), out, "weapon/held/soul_cleaver.png")
    print("weapon anchors (frame pixels):", anchors)

    # held guns: 48x48, turned around the shoulder at the centre of the frame, aiming at +x
    def grip(draw, hand, tilt=0., off=(6, 0), side=None):
        s = Sculpt(48, 48)
        c, n = math.cos(-tilt), math.sin(-tilt)

        def G(a, b, z=4.):  # gun space: along the barrel, down from the hand
            return hand[0] + a * c - b * n, hand[1] + a * n + b * c, z

        draw(s, G)
        for sh, h, z, bias in (((24, 24), hand, 8, 0), ((26, 24.5), side or G(*off)[:2], 0, -.1)):
            el = bend(sh, h, 5.6, 5.6, 1)
            s.limb((*sh, z), (*el, z), 2.1, 1.7, COAT, bias)
            s.limb((*el, z + .5), (h[0], h[1], z + .5), 1.7, 1.4, COAT, bias)
            s.ball(h[0], h[1], z + 1.5, 1.7, 1.7, HORN, 0, bias + .15)
        s.ball(23.6, 23.4, 11, 3, 2.5, STEEL, -.35, .06)
        return s.render(rim=None)

    def revolver(opened=0., hot=0.):
        def draw(s, G):
            s.limb(G(0, -1), G(-1.5, 3), 1.6, 1.8, BONE)
            s.limb(G(-1, -2.4), G(4, -2.4), 2, 1.9, IRON, .1)
            s.limb(G(4, -3, 5), G(13, -3, 5), 1.5, 1.4, STEEL, .05)
            s.limb(G(5, -1.2), G(10, -1.4), 1, .9, IRON)
            s.ball(*G(2.6, -2 + opened * 3.6, 6), 2.3, 2, STEEL, 0, .1)
            s.ball(*G(6, -5, 7), 2, 1.8, BONE, 0, .15)
            x, y, _ = G(6.6, -5)
            s.dot(x, y, EMBER, .8)
            if hot:
                s.paint(*G(12.6, -3)[:2], 1.8, 1.4, EMBER, hot)
        return draw

    def shotgun(opened=0., hot=0., shells=0):
        def draw(s, G):
            k, m = math.cos(opened), math.sin(opened)

            def O(a, b, z):  # barrels hinge at the receiver
                a, b = a - 3, b + 1
                return G(3 + a * k - b * m, -1 + a * m + b * k, z)

            s.limb(G(0, -.6), G(-7, 2), 1.7, 2.4, HORN, .1)
            s.limb(G(0, -2), G(3, -2), 2.7, 2.6, IRON, .12)
            s.limb(O(4, -3.8, 4), O(15, -3.8, 4), 1.5, 1.5, STEEL)
            s.limb(O(4, -1.4, 5), O(15, -1.4, 5), 1.6, 1.6, STEEL, .08)
            s.limb(O(5, .6, 6), O(10, .6, 6), 1.5, 1.3, HORN, .12)
            s.limb(O(12, -4, 7), O(12, -1, 7), .9, .9, GOLD)
            if hot:
                s.paint(*O(14.6, -2.4, 0)[:2], 1.8, 3, EMBER, hot)
            for i in range(shells):
                s.ball(*G(-1 - i * 3, -7 - i * 2, 9), 1.5, 1.1, EMBER, .6 + i, .2)
        return draw

    H = (33, 26)
    rows = [[grip(revolver(), H)],
            [grip(revolver(hot=.95), (31, 25.5)), grip(revolver(hot=.7), (31, 24.5), .45), grip(revolver(hot=.45), (32, 25), .25), grip(revolver(), H, .08)],
            [grip(revolver(), (32, 25), .4), grip(revolver(1.), (31, 25), .7, side=(29, 32)), grip(revolver(1.), (31, 25), .7, side=(27, 35)),
             grip(revolver(1.), (31, 25), .7, off=(2, 3)), grip(revolver(1.), (31, 25), .65, off=(2, 2)), grip(revolver(), (32, 25.5), .2, off=(3, 0))]]
    save(sheet([[f for f in r] for r in rows], 48, 48), out, "weapon/held/revolver.png")
    H = (31, 27)
    rows = [[grip(shotgun(), H, off=(8, 1))],
            [grip(shotgun(hot=1.), (28.5, 26.5), off=(8, 1)), grip(shotgun(hot=.75), (28.5, 25.5), .32, off=(8, 1)), grip(shotgun(hot=.5), (30, 26.5), .18, off=(8, 1)), grip(shotgun(), H, .05, off=(8, 1))],
            [grip(shotgun(.45), H, .25, off=(7, 3)), grip(shotgun(.95, shells=2), (31, 26), .4, off=(6, 5)), grip(shotgun(.95), (31, 26), .4, side=(27, 35)),
             grip(shotgun(.95), (31, 26), .4, off=(3, 1)), grip(shotgun(.95), (31, 26), .4, off=(4, 1)), grip(shotgun(), (31, 26), .15, off=(8, 1))]]
    save(sheet(rows, 48, 48), out, "weapon/held/shotgun.png")


# ================================================================ weapons (barrel towards +x)
def weapons(out):
    # Perdition: long revolver with a skull biting down on the barrel
    s = Sculpt(48, 48)
    s.limb((17, 27, 0), (11, 37, 0), 3.6, 4.2, HORN)
    s.limb((11, 37, 1), (9, 38, 1), 3.4, 2.4, BONE)
    s.limb((18, 21, 0), (44, 21, 0), 2.6, 2.4, STEEL)
    s.limb((22, 25, -1), (38, 25, -1), 1.6, 1.4, IRON)
    s.limb((43, 21, 2), (45, 21, 2), 3, 3, IRON)
    s.poly([(41, 16), (43, 16), (43, 19), (40, 19)], 5, STEEL, .7)
    s.limb((15, 23, 0), (24, 23, 0), 4.4, 4.2, IRON, .05)
    s.limb((19, 24, 3), (25, 24, 3), 4.4, 4.4, STEEL)
    for k in (-2, 1):
        s.stroke(19, 24 + k, 26, 24 + k, STEEL, .12)
    for a in ((16, 29), (18, 32), (21, 32), (23, 29)):
        s.ball(a[0], a[1], 0, 1.2, 1.2, IRON)
    s.limb((13, 20, 2), (9, 16, 2), 1.7, 1, STEEL)
    sk = Sculpt(48, 48)
    skull(sk, 20, 18, .52, .12, .15, 6, .8)
    rev = s.render()
    head = sk.render()
    rev.blit(head, 8, 0, flip=True)
    save(rev, out, "weapon/perdition_revolver.png")

    # Requiem: sawn-off double barrel, ember breathing out of the vents
    s = Sculpt(48, 48)
    s.limb((16, 26, 0), (4, 33, 0), 3.4, 5, HORN, .05)
    s.limb((4, 33, 1), (3, 34, 1), 5, 4.6, IRON)
    s.limb((16, 25.5, 2), (44, 25.5, 2), 3, 3, STEEL)
    s.limb((16, 21, 0), (44, 21, 0), 3, 3, STEEL, -.06)
    s.limb((13, 23.5, 3), (20, 23.5, 3), 5, 4.6, IRON, .08)
    s.limb((25, 28, 4), (35, 28, 4), 3.4, 3, HORN, .1)
    for i in range(4):
        s.stroke(26 + i * 3, 26, 25 + i * 3, 31, HORN, .02)
    for x in (23, 39):
        s.limb((x, 19.5, 6), (x, 27.5, 6), 1.2, 1.2, GOLD, -.1)
    for x in (29, 32, 35):
        s.paint(x, 20.5, 1, 1.4, EMBER, .8)
    s.limb((16, 31, 0), (20, 31, 0), 1.1, 1.1, IRON)
    s.limb((14, 18, 4), (11, 15, 4), 1.4, 1, STEEL)
    s.paint(16, 23.5, 2.4, 2.4, BONE, .85)
    s.paint(15.4, 23, .8, .9, BONE, 0)
    s.paint(17.6, 23, .8, .9, BONE, 0)
    save(s.render(), out, "weapon/requiem_shotgun.png")

    # Vesper: rib-bone crossbow with a gold bolt
    s = Sculpt(48, 48)
    s.limb((10, 25, 0), (38, 24, 0), 2.6, 2, IRON, .06)
    s.limb((14, 27, 0), (9, 36, 0), 2.6, 3, HORN)
    s.chain([(35, 24, 4), (39, 16, 4), (35, 8, 4), (28, 4, 4)], 2.6, .8, BONE)
    s.chain([(35, 25, 3), (38, 32, 3), (34, 39, 3), (27, 43, 3)], 2.5, .8, BONE, -.1)
    for a, b in (((38, 17), (43, 14)), ((37, 11), (41, 7)), ((38, 31), (43, 34)), ((36, 37), (40, 41))):
        s.limb((a[0], a[1], 3), (b[0], b[1], 3), 1.4, .5, BONE)
    s.limb((13, 22, 6), (42, 22, 6), .9, .9, GOLD, .15)
    s.poly([(41, 19), (47, 22), (41, 25)], 8, GOLD, .85)
    s.poly([(10, 19), (15, 21), (15, 23), (10, 25)], 7, FLESH, .6)
    im = s.render()
    string = Img(48, 48)
    string.line(28, 5, 15, 22, BONE[5])
    string.line(27, 42, 15, 22, BONE[4])
    string.blit(im, 0, 0)
    save(string, out, "weapon/vesper_crossbow.png")


# ================================================================ particles
def fx(out):
    frames = []
    for i in range(5):  # same 48x68 x 5 layout as gunshot2.png
        im = Img(48, 68)
        w = (5.5, 4.2, 3, 1.8, .8)[i]
        for y in range(68):
            c = 24 + (noise(y * .12, i * 3, 4) - .5) * i * 2.4
            for x in range(48):
                d = abs(x + .5 - c) / w
                if d < 1 and rnd(x, y, i) > i * .13:
                    im.set(x, y, EMBER[max(1, int(6.9 - d * 3.4 - i * .55))])
            if rnd(y, i, 8) < .1 + i * .04:
                im.set(24 + (rnd(y, i, 9) - .5) * (10 + i * 5), y, EMBER[4 - i // 2])
        frames.append(im)
    save(sheet([frames], 48, 68), out, "particle/tracer_ember.png")

    frames = []
    for i in range(5):  # muzzle flash, fires towards +x from the left edge
        im, p = Img(48, 48), i / 4
        for y in range(48):
            for x in range(48):
                dx, dy = x - 6, y - 23.5
                a, d = math.atan2(dy, dx), math.hypot(dx, dy)
                reach = (12 + 28 * abs(math.cos(a * 2.5)) ** 5 * math.cos(a / 2) ** 2) * (.75 + p) * (1 if i < 3 else .85)
                q = 1 - d / reach - p * .62 + (noise(x * .3, y * .3, i) - .5) * .5 * p
                if dx > -5 and q > 0 and abs(a) < 1.9:
                    im.set(x, y, EMBER[min(6, int(1.5 + q * 8))])
        frames.append(im)
    save(sheet([frames], 48, 48), out, "particle/muzzle_flash.png")

    frames = []
    for i in range(6):  # bullet impact
        im, p = Img(32, 32), i / 5
        for k in range(11):
            a = k / 11 * TAU + rnd(k, 0, 2) * .5
            far = (9 + rnd(k, 1, 2) * 7) * (p + .12) ** .4
            tail = max(0, far - 9 * (1 - p) - 1)
            im.line(16 + math.cos(a) * tail, 16 + math.sin(a) * tail + p * p * 4, 16 + math.cos(a) * far, 16 + math.sin(a) * far + p * p * 4,
                    EMBER[max(1, 6 - int(p * 5))])
        r = 4.6 * (1 - p) ** 1.8
        for y in range(32):
            for x in range(32):
                if math.hypot(x - 15.5, y - 15.5) < r:
                    im.set(x, y, EMBER[6])
        frames.append(im)
    save(sheet([frames], 32, 32), out, "particle/impact_spark.png")

    smoke = ramp("120a0e 21151a 352227 4b3132")
    puffs = [(0, 0, 1.)] + [(math.cos(k * 2.4) * (.45 + rnd(k, 1, 6) * .4), math.sin(k * 2.4) * (.45 + rnd(k, 1, 6) * .4), .4 + rnd(k, 2, 6) * .3) for k in range(11)]
    frames = []
    for i in range(9):
        im, p = Img(64, 64), i / 8
        r = 8 + 17 * p ** .45
        for y in range(64):
            for x in range(64):
                dx, dy = x - 31.5, y - 34 + p * 6
                lump = noise(x * .16, y * .16 + p * 2, 6)
                q = max(1 - math.hypot(dx - a * r, dy - b * r) / (r * g * .82) for a, b, g in puffs) + (lump - .5) * .35
                hole = noise(x * .15 + 40, y * .15 + p, 12)
                if q <= 0 or hole < (p - .35) * 1.35:
                    continue
                heat = q * 1.1 + .75 - p * 1.6 + (lump - .5) * .7
                if heat > .1:
                    im.set(x, y, EMBER[min(6, int(1 + heat * 6 + bayer(x, y) * .5))])
                else:
                    im.set(x, y, shade(smoke, .75 - (dy + 12) / 48 + (lump - .5) * .5, x, y))
        sparks(im, 32, 32, 30, 14, p * .9, 21)
        frames.append(im)
    save(sheet([frames], 64, 64), out, "particle/explosion.png")

    frames = []
    for i in range(6):  # rune ring for landing a shot on the beat
        im, p = Img(64, 64), i / 5
        r, w = 8 + 22 * p ** .6, 4.2 * (1 - p) + .7
        for y in range(64):
            for x in range(64):
                dx, dy = x - 31.5, y - 31.5
                a, d = math.atan2(dy, dx) + p * .7, math.hypot(dx, dy)
                n = r + (2.5 if abs((a / TAU * 8) % 1 - .5) < .09 else 0)
                e = abs(d - n) / w
                if e < 1 and rnd(x, y, 3) > p * .55 - .1:
                    im.set(x, y, EMBER[max(1, int(6.8 - e * 2 - p * 3.4))])
        frames.append(im)
    save(sheet([frames], 64, 64), out, "particle/beat_ring.png")


# ================================================================ props
def props(out):
    frames = []
    for i in range(8):
        im, s = Img(32, 48), Sculpt(32, 48)
        s.limb((16, 26, 0), (16, 45, 0), 1.8, 1, IRON, .1)
        s.chain([(16, 39, -1), (22, 39, -1), (24, 34, -1)], 1.2, .7, IRON)
        s.poly([(10, 21), (22, 21), (19, 28), (13, 28)], 2, IRON, .5, (-.05, -.03))
        for x in (10, 14, 18, 22):
            s.limb((x, 23, 4), (x + (x - 16) * .3, 17, 4), 1.1, .5, IRON, .15)
        flame(im, 16, 24, 14, 21, i / 8, 3)
        im.blit(s.render(), 0, 0)
        frames.append(im)
    save(sheet([frames], 32, 48), out, "prop/torch.png")

    frames = []
    for i in range(8):  # hanging cage brazier
        im, t = Img(32, 80), i / 8
        for y in range(0, 26):
            im.set(15 + (y // 3) % 2, y, IRON[4 if y % 3 else 2])
            im.set(16 - (y // 3) % 2, y, IRON[1])
        back = [(16 + 10 * math.cos(a), a) for a in (3.6, 4.4, 5.2, 5.8)]
        for x, _ in back:
            im.line(x, 32, x, 70, IRON[1])
        flame(im, 16, 71, 17, 37, t, 6)
        for y, r in ((31, 7), (39, 11), (50, 12), (61, 12), (71, 9)):
            for k in range(60):
                a = k / 60 * TAU
                hot = .35 + .4 * (math.sin(a) > 0) + .1 * math.sin(t * TAU + y)
                if math.sin(a) > -.1 or k % 3:
                    im.set(16 + math.cos(a) * r, y + math.sin(a) * 2.2, IRON[2] if math.sin(a) < 0 else shade(HORN, hot, 0, 0, 0))
        for x0, x1 in ((9, 5), (13, 12), (19, 20), (23, 27)):
            im.line(x0, 32, x1, 41, HORN[2])
            im.line(x1, 41, x1, 62, HORN[2])
            im.line(x1, 62, x0, 72, HORN[2])
        im.line(16, 26, 9, 31, IRON[4])
        im.line(16, 26, 23, 31, IRON[3])
        frames.append(im.outline())
    save(sheet([frames], 32, 80), out, "prop/cage_brazier.png")

    frames = []
    for i in range(6):  # health crystal
        s, g = Sculpt(48, 48), math.sin(i / 6 * TAU) * .08
        shards = [(24, 42, 23, 5, 5, 0), (17, 42, 12, 16, 4, 1), (31, 42, 35, 13, 4, 1), (12, 43, 3, 26, 3, 2), (36, 43, 45, 25, 3, 2), (26, 43, 30, 22, 4, 3)]
        for bx, by, tx, ty, w, z in shards:
            dx, dy = tx - bx, ty - by
            l = math.hypot(dx, dy)
            nx, ny = -dy / l * w, dx / l * w
            hx, hy = lerp(bx, tx, .68), lerp(by, ty, .68)
            mx, my = bx + nx * .15, by + ny * .15
            s.poly([(bx - nx * .7, by - ny * .7), (hx - nx, hy - ny), (tx, ty), (mx, my)], z * 3, TEAL, .74 + g, (-.02, -.016))
            s.poly([(bx + nx * .7, by + ny * .7), (hx + nx, hy + ny), (tx, ty), (mx, my)], z * 3 + .5, TEAL, .4 + g, (0, -.014))
        for x, y, r in ((14, 44, 5), (24, 45, 6), (34, 44, 5), (8, 46, 3), (41, 46, 3)):
            s.ball(x, y, 20, r, r * .7, STONE)
        im = s.render(rim=None)
        for k in range(5):
            p = (rnd(k, 1, 4) + i / 6) % 1
            im.set(6 + rnd(k, 2, 4) * 36, 40 - p * 36, TEAL[5 if p < .5 else 4])
        frames.append(im)
    save(sheet([frames], 48, 48), out, "prop/health_crystal.png")

    frames = []
    for i in range(4):  # skull urn, a natural exploding barrel
        s, g = Sculpt(48, 48), .84 + .16 * math.sin(i / 4 * TAU)
        s.chain([(24, 40, -8), (24, 30, -8), (24, 18, -8), (24, 10, -8)], 11, 5, HORN, .05)
        for x in (16, 21, 27, 32):
            s.chain([(24 + (x - 24) * 1.2, 36, 2), (lerp(24, x, .8), 20, 1), (lerp(24, x, .7), 11, 1), (24 + (x - 24) * 1.35, 4, 1)], 1.8, .6, BONE, -.12)
        skull(s, 14, 36, .62, -.1, .1, 8, 0, glow=g)
        skull(s, 34, 38, .58, .15, .2, 8, 0, glow=g)
        skull(s, 25, 31, .66, 0, .5, 12, 0, glow=g)
        frames.append(s.render())
    save(sheet([frames], 48, 48), out, "prop/skull_urn.png")


# ================================================================ tiles
def brick(seed, crack=0., hot=False, rows=4, top=False):
    im, hgt = Img(32, 32), 32 // rows
    for y in range(32):
        r = y // hgt
        shift = 8 if r % 2 else 0
        for x in range(32):
            c = ((x + shift) % 32) // 16
            bx, by = (x + shift) % 16, y % hgt
            tone = .40 + rnd(c, r, seed) * .16 + (noise(x * .5, y * .5, seed, 16, 16) - .5) * .3
            if by == 0 or bx == 0:
                col = STONE[0]
            else:
                if by == 1:
                    tone += .2
                elif by == hgt - 1:
                    tone -= .16
                if bx == 1:
                    tone += .08
                elif bx == 15:
                    tone -= .12
                if rnd(x // 2, y // 2, seed + 4) < .05:
                    tone -= .2
                col = shade(STONE, tone, x, y)
            im.set(x, y, col)
    if crack:
        for k in range(3):
            x, y = 6 + rnd(k, 0, seed) * 20, 2 + rnd(k, 1, seed) * 6
            for n in range(int(26 * crack)):
                x += (rnd(n, k, seed + 1) - .5) * 2.6
                y += .5 + rnd(n, k, seed + 2) * .7
                if 2 <= x < 30 and y < 30:
                    im.set(x, y, EMBER[5 if rnd(n, k, 9) > .55 else 3] if hot else STONE[0])
                    if hot:
                        for d in (-1, 1):
                            im.set(x + d, y, EMBER[1])
                    else:
                        im.set(x + 1, y, STONE[1])
    return im


def tiles(out):
    save(brick(1), out, "tile/hell_brick.png")
    save(brick(5, .9), out, "tile/hell_brick_cracked.png")
    save(brick(9, 1, True), out, "tile/hell_brick_ember.png")

    im = brick(3)  # walkable top: worn capstone with a trim
    for y in range(12):
        for x in range(32):
            edge = 1 if rnd(x // 3, 0, 6) < .3 else 0
            if y < edge:
                im.set(x, y, STONE[3] if y else (0, 0, 0, 0))
            elif y < 8:
                t = .78 - y * .065 + (noise(x * .4, y * .5, 2, 0, 0) - .5) * .25
                im.set(x, y, STONE[0] if x == 0 else shade(STONE, t + (.12 if y == edge else 0), x, y))
            elif y == 8:
                im.set(x, y, STONE[0])
            elif y < 11:
                im.set(x, y, shade(HORN, .5 - (y - 9) * .15 + (.25 if x % 8 == 4 else 0), x, y, 0))
            else:
                im.set(x, y, STONE[0])
    save(im, out, "tile/hell_floor.png")

    for name in ("top", "mid", "base"):
        im = Img(32, 32)
        for y in range(32):
            half = 11
            if name == "top":
                half = 16 if y < 6 else 14 if y < 9 else 11
            elif name == "base":
                half = 16 if y >= 25 else 14 if y >= 20 else 11
            for x in range(16 - half, 16 + half):
                u = (x + .5 - 16) / half
                t = .55 - u * .42 + (noise(x * .4, y * .25, 7, 0, 8) - .5) * .16
                if half == 11:
                    t += .13 if (x - 5) % 4 == 1 else -.17 if (x - 5) % 4 == 3 else 0
                else:
                    t += .1
                if name == "top" and y in (0, 6, 9) or name == "base" and y in (20, 25):
                    t += .25
                if name == "top" and y in (5, 8, 10) or name == "base" and y in (19, 24, 31):
                    t -= .35
                if x in (16 - half, 15 + half):
                    t = 0
                im.set(x, y, shade(STONE, t, x, y))
        save(im, out, "tile/pillar_%s.png" % name)

    im = Img(33, 15)  # drop-in replacement for metal_slab.png
    for y in range(15):
        for x in range(33):
            if y < 5:
                t = .8 - y * .13 + (.12 if x % 8 == 4 and y == 2 else 0)
                im.set(x, y, shade(IRON, t if y else .95, x, y))
            elif y == 5:
                im.set(x, y, INK)
            elif y < 12:
                on = (x + y) % 8 < 2 or (x - y) % 8 < 2
                if on:
                    im.set(x, y, shade(IRON, .5 - (y - 5) * .045, x, y))
            elif y < 14:
                im.set(x, y, shade(STONE, .55 - (y - 12) * .25, x, y))
            else:
                im.set(x, y, INK)
    save(im, out, "tile/iron_grate.png")

    s = Sculpt(32, 32)
    for i, (x, h) in enumerate(((4, 20), (12, 26), (20, 22), (28, 27))):
        s.poly([(x - 4, 31), (x + (i % 2) - .5, 31 - h), (x + .5, 31)], 1, STEEL, .72, (0, -.012))
        s.poly([(x + .5, 31), (x + (i % 2) - .5, 31 - h), (x + 4, 31)], 1, STEEL, .3, (0, -.012))
        if i % 2:
            s.paint(x + .5, 31 - h + 4, 2, 6, FLESH, .5)
    for x in range(0, 32, 8):
        s.ball(x + 4, 31, 5, 5, 3, IRON)
    save(s.render(rim=None), out, "tile/spikes.png")

    for name in ("lava", "lava_top"):
        im = Img(32, 32)
        for y in range(32):
            for x in range(32):
                n = fbm(x / 8, y / 8, 31, 4, 4, 3)
                vein = 1 - abs(n - .5) * 7
                q = clamp(vein) * .75 + (n - .3) * .3
                if name == "lava_top":
                    surf = 5 + math.sin(x / 32 * TAU) * 1.6 + math.sin(x / 32 * TAU * 3) * .9
                    if y < surf:
                        continue
                    q += clamp(1 - (y - surf) / 5) * .8
                im.set(x, y, EMBER[max(0, min(6, int(q * 6 + 1 + bayer(x, y) * .7)))])
        save(im, out, "tile/%s.png" % name)


# ================================================================ interface
def hexagon(cx, cy, r):
    return [(cx + r * math.sin(k / 6 * TAU), cy - r * math.cos(k / 6 * TAU)) for k in range(6)]


def ui(out):
    # one row per RhythmMultiplier level, four pulse frames per row
    looks = [("1", IRON, 0.), ("2", BONE, .0), ("4", GOLD, .1), ("8", ramp("35090f 74110f b4400d e07416 fb9a28 ffca54 fff2b0"), .2), ("16", EMBER, .3)]
    rows = []
    for lvl, (txt, rmp, hot) in enumerate(looks):
        row = []
        for f in range(4):
            g = [0, .09, .16, .07][f] * (1 if lvl else .3)
            im = Img(64, 64)
            outer, inner = hexagon(32, 32, 24), hexagon(32, 32, 18.5)
            if lvl == 4:  # wings of fire at full combo
                for sd in (-1, 1):
                    for y in range(20, 45):
                        for x in range(0, 14):
                            v = x / 14
                            q = v - abs(y - 32) / 11 + (noise(x * .3 + f * 2, y * .35, 5 + sd, 8) - .5) * 1.1
                            if q > .15:
                                im.set(x if sd < 0 else 63 - x, y, EMBER[min(3, 1 + int(q * 2.4))])
            for y in range(64):
                for x in range(64):
                    if inside(inner, x + .5, y + .5):
                        n = noise(x * .15, y * .15, 3)
                        im.set(x, y, INK if n > .4 or lvl == 0 else (26, 12, 16))
                    elif inside(outer, x + .5, y + .5):
                        n = fbm(x * .16, y * .16 + f * .4, 11 + lvl, 0, 0, 3)
                        im.set(x, y, shade(rmp, .42 + (n - .5) * .9 + (32 - y) * .006 + g + hot * .25, x, y))
            for k, (x, y) in enumerate(hexagon(32, 32, 24)):  # thorns
                a = k / 6 * TAU
                l = 7 if k in (0, 3) else 4
                nx, ny = math.sin(a), -math.cos(a)
                th = [(x - ny * 3.4 - nx * 2, y + nx * 3.4 - ny * 2), (x + nx * l, y + ny * l), (x + ny * 3.4 - nx * 2, y - nx * 3.4 - ny * 2)]
                for yy in range(64):
                    for xx in range(64):
                        if inside(th, xx + .5, yy + .5):
                            im.set(xx, yy, shade(rmp, .72 + g, xx, yy, .2))
            im.outline()
            x = 32 - (len(txt) * 9 + 7) // 2 - 1
            for ch in txt:
                im.blit(glyph(ch, rmp if lvl else STEEL, .02 - g * .4), x, 22)
                x += 9
            for j, r in enumerate(("1.1", ".1.", "1.1")):
                for i, c in enumerate(r):
                    if c == "1":
                        im.set(x + 4 + i, 35 + j, (rmp if lvl else STEEL)[5])
            row.append(im)
        rows.append(row)
    save(sheet(rows, 64, 64), out, "ui/multiplier_hex.png")

    order = "0123456789,x"
    save(sheet([[glyph(c, r) for c in order] for r in (BONE, EMBER)], 14, 20), out, "ui/digits.png")
    save(sheet([[label("MISS", STEEL, False)], [label("GOOD", BONE, False)], [label("PERFECT", EMBER)]], 96, 16), out, "ui/judgement.png")

    rows = []  # beat markers sliding into the crosshair; points right, rotate by pi for the left one
    for rmp in (STEEL, EMBER):
        im = Img(16, 32)
        for y in range(3, 29):
            x = 12 - abs(y - 15.5) * .72
            for k in range(3):
                im.set(x - k, y, rmp[6 - k])
        rows.append([im.outline()])
    save(sheet(rows, 16, 32), out, "ui/beat_chevron.png")

    im = Img(32, 32)
    for sx, sy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        for k in range(5, 14):
            w = 1 if k in (7, 8) else 0
            for q in range(-w, w + 1):
                for e in (0, 1):
                    px = 15 + e if sx == 0 else (15 - k if sx < 0 else 16 + k)
                    py = 15 + e if sy == 0 else (15 - k if sy < 0 else 16 + k)
                    im.set(px + (q if sy else 0), py + (q if sx else 0), EMBER[4] if k < 7 else BONE[6 if k < 11 else 5])
    im.rect(15, 15, 2, 2, BONE[6])
    save(im.outline(), out, "ui/crosshair.png")

    # HUD bar: frame and fills share one canvas so they can be drawn at the same transform
    W, H = 256, 48
    def slot(x, y, pad):
        d = abs(x + .5 - W / 2)
        return 8 + pad <= 128 - d - (y - 18) * .9 and 18 + pad <= y < 30 - pad and d > 6
    frame, hp, ult = Img(W, H), Img(W, H), Img(W, H)
    for y in range(H):
        for x in range(W):
            if slot(x, y, 0):
                frame.set(x, y, INK + (225,) if slot(x, y, 2) else shade(BONE, .72 - (y - 18) * .035, x, y, .2))
            if slot(x, y, 2) and abs(x + .5 - W / 2) + abs(y + .5 - H / 2) > 24.5:  # keep clear of the emblem
                left = x < W / 2
                n = fbm(x * .07, y * .22, 5 if left else 8, 0, 0, 3)
                c = shade(TEAL if left else GOLD, .62 + (n - .5) * .9 - (y - 23) * .03, x, y)
                (hp if left else ult).set(x, y, c)
    for y in range(H):
        for x in range(W):
            d = abs(x + .5 - W / 2) + abs(y + .5 - H / 2)
            if d < 23.5:
                c = INK if d > 22 else shade(BONE, .85 - y * .009, x, y, .2) if d > 20 else INK
                if d <= 20:
                    c = shade(FLESH, .22 - d * .008 + (y - 24) * .008, x, y, .5)
                frame.set(x, y, c)
    s = Sculpt(48, 48)
    skull(s, 25, 28, .72, 0, .3, 0, .95)
    frame.blit(s.render(rim=None), W // 2 - 24, 0)
    frame.outline()
    save(frame, out, "ui/hud_bar_frame.png")
    save(hp, out, "ui/hud_bar_health.png")
    save(ult, out, "ui/hud_bar_ultimate.png")


# ================================================================ background, 640x240 per layer, tiles in x
W, H = 640, 240
FAR = ramp("5a1f18 6d2a1c 853820 9d4a27")
MID = ramp("260e13 361417 491c19 5e281d 7a3a24")
NEAR = ramp("0c060a 160b0f 211015 30181a 452420")


def wrap(im, x, y, c):
    if 0 <= y < H:
        im.set(int(x) % W, int(y), c)


def tower(im, x0, w, top, rmp, seed, lit, base=H, stripe=4):
    """Ruined deco skyscraper with a shattered crown."""
    for i in range(w):
        crown = top + int(rnd(i // 5, 0, seed) * 16) + int(rnd(i // 2, 1, seed) * 5) + (abs(i - w // 2) * 14 // w)
        for y in range(crown, base):
            q = (y - crown) / 60
            t = .52 - i / w * .35 + (.18 if i % stripe == 0 else 0) - (.2 if i % stripe == stripe - 1 else 0)
            t += (noise(i * .2, y * .06, seed) - .5) * .3 - clamp(q, 0, 1) * .08
            c = shade(rmp, t, x0 + i, y)
            if y > crown + 9 and i % stripe in (1, 2) and y % 9 in (3, 4, 5, 6) and 2 < i < w - 2:
                k = rnd(i // stripe, y // 9, seed + 2)
                c = EMBER[5] if k < lit * .4 else EMBER[4] if k < lit else rmp[0]
            wrap(im, x0 + i, y, c)
        if rnd(i, 5, seed) < .13:  # bent rebar
            for k in range(3 + int(rnd(i, 6, seed) * 9)):
                wrap(im, x0 + i + k // 4, crown - k, rmp[0])


def ridge(im, base, amp, rmp, seed, freq, sharp=1.):
    """Jagged rock with slanted facets."""
    for x in range(W):
        n = fbm(x * freq / W, 0, seed, freq, 0, 5)
        top = base - amp * abs(n - .32) ** sharp * 2
        for y in range(int(top), H):
            f = noise((x + y * .55) * 40 / W, y * .045, seed + 3, 40)
            g = noise((x - y * .35) * 80 / W, y * .09, seed + 6, 80)
            wrap(im, x, y, shade(rmp, .12 + f * .5 + g * .28 + (.2 if y < top + 2 else 0) - clamp((y - top) / 160) * .3, x, y))


def sky(out):
    im = Img(W, H)
    sx, sy = 430, 92
    for y in range(H):
        for x in range(W):
            dx = min(abs(x - sx), W - abs(x - sx))
            d = math.hypot(dx, (y - sy) * 1.25)
            c1 = fbm(x * 7 / W, y * .034, 3, 7, 0, 5)
            c2 = fbm(x * 14 / W + 3, y * .085 + c1 * 2.2, 8, 14, 0, 4)
            v = .16 + y / H * .52 + .42 * math.exp(-d / 95) + (c1 - .5) * .62 + (c2 - .5) * .42
            col = shade(SKY, clamp(v, .02, .97), x, y, .7)
            d = math.hypot(dx, y - sy)
            if d < 27 + math.sin(math.atan2(y - sy, x - sx) * 9) * .8:  # eclipse
                e = 27 - d
                col = EMBER[6] if e < 1.6 else EMBER[5] if e < 2.8 else EMBER[3] if e < 4 else SKY[0]
            elif d < 33 and bayer(x, y) < .5 - (d - 27) / 6:
                col = SKY[7]
            im.set(x, y, col)
    for k, (bx, w) in enumerate(((96, 3), (110, 1), (560, 2))):  # falling fire in the distance
        for y in range(H):
            for i in range(-w, w + 1):
                if rnd(i, y // 5, k) > .1 + .35 * abs(i) / (w + 1):
                    wrap(im, bx + i - y * .16, y, SKY[7] if abs(i) < w / 2 else EMBER[4])
    save(im, out, "background/ParallaxInferno/1_sky.png")


def far(out):
    im = Img(W, H)
    for k, (cx, cy, r) in enumerate(((60, 66, 36), (300, 54, 27), (530, 80, 30), (206, 108, 15))):  # floating crags
        for x in range(-r, r + 1):
            e = math.sqrt(1 - (x / (r + 1)) ** 2)
            top = -4 - e * 7 * noise(x * .16 + 50, k, 4)
            bot = e * r * (.35 + 1.5 * noise(x * .22 + 90, k, 9)) * (1.2 - abs(x) / r)
            for y in range(int(top), int(bot) + 1):
                wrap(im, cx + x, cy + y, shade(FAR, .72 - (y - top) / (r * 2) - x / r * .22 + (noise((x + y) * .2, y * .1, k) - .5) * .5, x, y))
    for i in range(17):
        tower(im, int(i * W / 17 + rnd(i, 1, 40) * 14), 16 + int(rnd(i, 2, 40) * 24), 104 + int(rnd(i, 3, 40) * 66), FAR, 60 + i, .05, stripe=4)
    ridge(im, 236, 62, FAR, 12, 9)
    save(im, out, "background/ParallaxInferno/2_far_city.png")


def mid(out):
    im = Img(W, H)
    for x, w, t, sd in ((10, 46, 62, 1), (62, 30, 118, 2), (150, 38, 96, 3), (196, 54, 40, 4), (256, 28, 128, 5), (478, 34, 110, 6), (520, 58, 52, 7), (590, 36, 104, 8)):
        tower(im, x, w, t, MID, 100 + sd, .13, stripe=5)
    # the Hell Gate: two pylons, a lintel and a horned skull
    s = Sculpt(150, 170)
    for x in (22, 104):
        s.poly([(x, 30), (x + 24, 30), (x + 28, 170), (x - 4, 170)], 0, MID, .5, (-.018, -.002))
        s.poly([(x - 5, 24), (x + 29, 24), (x + 25, 34), (x - 1, 34)], 3, MID, .85, (-.012, -.02))
        for k in (6, 12, 18):
            s.stroke(x + k, 36, x + k, 169, MID, .05)
            s.stroke(x + k + 1, 36, x + k + 1, 169, MID, .72)
        for a in (0, 1):
            sd = -1 if x < 60 else 1
            s.chain([(x + 12 + sd * a * 8, 24, 0), (x + 12 + sd * (8 + a * 8), 12, 0), (x + 12 + sd * (6 + a * 10), 0, 0)], 4, .6, MID)
    s.poly([(26, 44), (124, 44), (124, 62), (26, 62)], 2, MID, .42, (0, -.025))
    bone = ramp("260e13 3b1a19 57291f 7b412a a4613a c98a55 e3b27c")
    # frontal skull
    s.chain([(62, 40, 6), (46, 30, 6), (40, 14, 6), (47, 2, 6)], 6, .8, MID, .2)
    s.chain([(88, 40, 6), (104, 30, 6), (110, 14, 6), (103, 2, 6)], 6, .8, MID, .05)
    s.ball(75, 45, 6, 19, 16, bone, 0, -.16)
    s.limb((75, 58, 8), (75, 74, 8), 13, 8, bone, -.08)  # long muzzle
    for sd in (-1, 1):
        s.limb((75 + sd * 6, 51, 20), (75 + sd * 20, 45, 14), 3.2, 2.4, bone, .06)  # scowling brow
        s.limb((75 + sd * 17, 57, 12), (75 + sd * 9, 68, 16), 3.6, 2, bone)  # cheekbone
        eye = [(75 + sd * 4.5, 56), (75 + sd * 15, 51), (75 + sd * 13, 58), (75 + sd * 7, 60)]
        s.poly(eye, 40, bone, 0)
        s.poly([(75 + sd * 6.5, 57), (75 + sd * 13.5, 53.5), (75 + sd * 11.5, 57.5), (75 + sd * 8, 58.8)], 41, EMBER, .85)
        s.poly([(75 + sd * 1, 64), (75 + sd * 4, 69), (75 + sd * 1.4, 70)], 40, bone, 0)
        s.stroke(75 + sd * 4, 34, 75 + sd * 7, 44, bone, .12)
    s.stroke(75, 31, 75, 48, bone, .2)
    for i in range(8):
        x = 65.2 + i * 2.8
        fang = 11 if i in (0, 7) else 5 + i % 2
        s.limb((x, 76 - abs(i - 3.5) * .8, 24), (x, 77 + fang, 24), 1.5, .5, bone, .12)
    gate = s.render(rim=None, outline=False)
    ox, oy = 306, 74
    ridge(im, 240, 74, MID, 27, 8)
    for y in range(oy + 60, H):  # light pouring through the arch
        for x in range(ox + 46, ox + 104):
            q = 1 - abs(x - ox - 75) / 32 + (noise(x * .1, y * .07, 5) - .5) * .5 - (H - y) / 420
            im.set(x, y, shade(SKY, .55 + q * .42, x, y, .8))
    for i in range(16):  # stairs
        w, y = 32 + i * 5, H - 48 + i * 3
        for x in range(-w, w):
            for k in range(3):
                im.set(ox + 75 + x, y + k, shade(MID, (.95 if k == 0 else .4 - k * .12) - abs(x) / w * .4, x, y))
    im.blit(gate, ox, oy)
    save(im, out, "background/ParallaxInferno/3_hell_gate.png")


def near(out):
    im = Img(W, H)
    for cx, top, w in ((46, 74, 26), (120, 142, 22), (292, 96, 24), (452, 60, 28), (590, 150, 22)):  # broken columns
        for x in range(-w // 2 - 5, w // 2 + 6):
            for y in range(top, H):
                b = 0
                crown = top + int(rnd((x + 60) // 4, cx) * 13)
                if y > 212:
                    b = 5
                elif y > 206:
                    b = 3
                if abs(x) > w / 2 + b - 1 or y < crown:
                    continue
                u = x / (w / 2 + b)
                t = .52 - u * .46 + (0 if b else .16 if x % 5 == 0 else -.14 if x % 5 == 3 else 0) + (.3 if y in (207, 213) else 0)
                t += (noise(x * .2 + 30, y * .08, cx) - .5) * .4
                wrap(im, cx + x, y, shade(NEAR, t, x, y))
                if u > .84:
                    wrap(im, cx + x, y, FLESH[1])
    for k, (px, sd) in enumerate(((190, 1), (372, -1), (532, 1))):  # crooked lamp posts
        for y in range(88, H):
            for i in range(3):
                wrap(im, px + i + (y - H) * .03 * sd, y, NEAR[3 - i])
        for j in range(30):
            a = j / 29
            wrap(im, px + sd * j - 4, 90 - math.sin(a * 3) * 9, NEAR[2])
            wrap(im, px + sd * j - 4, 91 - math.sin(a * 3) * 9, NEAR[1])
        lx = px + sd * 29 - 4
        for j in range(6):
            for i in range(-1 - j, 2 + j):
                wrap(im, lx + i, 90 + j, NEAR[2 if i < 0 else 1])
        for i in range(-3, 4):
            wrap(im, lx + i, 96, EMBER[6])
            wrap(im, lx + i, 97, EMBER[5] if abs(i) < 3 else NEAR[1])
        for y in range(98, 150):  # dithered light cone
            for i in range(-(y - 90) // 2, (y - 90) // 2 + 1):
                if bayer(lx + i, y) < .1 - (y - 98) / 90 - abs(i) / 90:
                    x = (lx + i) % W
                    if im.get(x, y)[3] == 0:
                        im.set(x, y, EMBER[5] + (70,))
    posts = [(190, 96), (372, 96), (532, 96), (830, 96)]
    for (x0, y0), (x1, y1) in zip(posts, posts[1:]):  # sagging wires
        for x in range(x0, x1):
            a = (x - x0) / (x1 - x0)
            for d in (0, 9):
                y = lerp(y0, y1, a) + math.sin(a * math.pi) * (24 + d) + d
                if im.get(x % W, int(y))[3] != 255:
                    wrap(im, x, y, NEAR[1])
    ridge(im, 240, 34, NEAR, 44, 12)
    for i in range(26):  # shards and rebar poking out of the rubble
        x, h = int(rnd(i, 1, 70) * W), 8 + int(rnd(i, 2, 70) * 24)
        for k in range(h):
            for w in range(max(1, (h - k) // 7)):
                wrap(im, x + w + k * (rnd(i, 3, 70) - .5), 228 - k, NEAR[3 if w == 0 else 1])
    save(im, out, "background/ParallaxInferno/4_ruins.png")


def embers(out):
    im = Img(W, H)
    fog = ramp("30121a 4a1a1b 6b2a20")
    for y in range(150, H):
        for x in range(W):
            n = fbm(x * 9 / W, y * .05, 50, 9, 0, 4) + (y - 215) / 90 - .28
            if n > .22 + bayer(x, y) * .18:
                im.set(x, y, shade(fog, n * 1.2, x, y) + (120,))
    save(im, out, "background/ParallaxInferno/6_haze.png")

    im = Img(W, H)  # separate from the haze, since embers repeat vertically and haze belongs to the ground
    for i in range(150):
        x, y, q = rnd(i, 1, 90) * W, rnd(i, 2, 90) ** .8 * H, rnd(i, 3, 90)
        c = EMBER[3 + int(q * 3)]
        wrap(im, x, y, c)
        if q > .55:
            wrap(im, x + 1, y - 1, EMBER[3])
        if q > .85:
            wrap(im, x + 1, y, EMBER[6])
            wrap(im, x, y + 1, EMBER[2])
    save(im, out, "background/ParallaxInferno/5_embers.png")


def crosshair(out):
    """Aim cursor. A ring closes in on its own ring and matches it on the beat."""
    bone, dim, gold, red = (ramp(c)[0] for c in ("e8dcc0", "8d7f6b", "ffc445", "ff4636"))

    def ring(im, r, width, c, gaps=False):
        m = im.w // 2
        for y in range(-m, m + 1):
            for x in range(-m, m + 1):
                if r - 0.5 <= math.hypot(x, y) < r + width - 0.5 and not (gaps and min(abs(x), abs(y)) < 3):
                    im.set(m + x, m + y, c)

    row = []
    for c, width in ((dim, 1), (gold, 2), (red, 2)):  # columns: normal / glow after a good shot / after a perfect one
        im = Img(25, 25)
        ring(im, 8, width, c, gaps=width == 1)
        for k in (-1, 0, 1):
            im.set(12 + k, 12, (255, 255, 255))
            im.set(12, 12 + k, (255, 255, 255))
        row.append(im.outline())
    save(sheet([row], 25, 25), out, "ui/crosshair_beat.png")

    rows = []  # rows: beat / reload / mark left by a press, columns: radius from 1 to 24
    for c, width in ((bone, 1), (gold, 2), (gold, 1)):
        row = []
        for r in range(1, 25):
            im = Img(55, 55)
            ring(im, r, width, c)
            row.append(im if len(rows) == 2 else im.outline())
        rows.append(row)
    save(sheet(rows, 55, 55), out, "ui/beat_ring.png")


GROUPS = dict(hero=hero, layered=layered, cinder=cinder, husk=husk, weapons=weapons, fx=fx, props=props, tiles=tiles, ui=ui, crosshair=crosshair, sky=sky, far=far, mid=mid, near=near, embers=embers)

if __name__ == "__main__":
    args = sys.argv[1:]
    target = ROOT
    if "--out" in args:
        i = args.index("--out")
        target = args[i + 1]
        del args[i:i + 2]
    bad = [a for a in args if a not in GROUPS]
    if bad:
        sys.exit("unknown group %s, pick from: %s" % (", ".join(bad), " ".join(GROUPS)))
    with ProcessPoolExecutor(max_workers=min(6, os.cpu_count() or 1)) as pool:
        names = args or list(GROUPS)
        if "hero" in names and "layered" in names:  # layered copies rows from the hero sheet
            hero(os.path.abspath(target))
            names = [g for g in names if g != "hero"]
        jobs = {g: pool.submit(GROUPS[g], os.path.abspath(target)) for g in names}
        for g, j in jobs.items():
            j.result()
            print("done", g)
