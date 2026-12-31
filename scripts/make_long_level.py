"""Stitches together a long side-scrolling level in the level.geo format.

    python scripts/make_long_level.py [columns] [output dir] [seed]

Defaults to 2000 columns in resource/level/long. Every section is passable: steps are at
most 4 tiles high and pits at most 5 wide, both within the player's jump.
"""
import json
import os
import random
import sys

ROWS = 20
BRICK, SLAB, PILLAR = "brick", "slab", "pillar"  # replaced with tile ids by paint()

# ids from initTiles and initTextures in Reference.cpp
HELL_BRICK, HELL_BRICK_CRACKED, HELL_BRICK_EMBER, HELL_FLOOR, IRON_GRATE, PILLAR_BASE, PILLAR_MID, PILLAR_TOP = range(502, 510)
# speed is relative to the tiles, so anything in front of them needs more than 1
BACKGROUND = [{"texture": 108, "speed": .08}, {"texture": 109, "speed": .16}, {"texture": 110, "speed": .4}, {"texture": 111, "speed": .64}]
FOREGROUND = [{"texture": 113, "speed": 1.3}, {"texture": 112, "speed": 1.3, "repeatY": True}]


def build(cols, seed=1):
    rng = random.Random(seed)
    g = [[None] * cols for _ in range(ROWS)]
    ground = 2  # height in tiles

    def column(x, h, ceiling=1):
        for r in range(ROWS):
            if r >= ROWS - h or r < ceiling:
                g[r][x] = BRICK

    def platform(x, w, h, tile):
        for i in range(x, min(x + w, cols - 2)):
            g[ROWS - 1 - h][i] = tile

    def flat(x, w):
        for i in range(w):
            column(x + i, ground)

    def hills(x, w):
        nonlocal ground
        i = 0
        while i < w:
            run = min(rng.randint(3, 8), w - i)
            for k in range(run):
                column(x + i + k, ground)
            i += run
            ground = max(1, min(6, ground + rng.choice((-3, -2, -1, 1, 2, 3))))

    def pits(x, w):
        i = 0
        while i < w:
            land, gap = rng.randint(5, 9), rng.randint(2, 5)
            for k in range(land + gap):
                if i + k < w:
                    column(x + i + k, ground if k < land else max(1, ground - 3))
            i += land + gap

    def climb(x, w):
        flat(x, w)
        for i in range(2, w - 6, 7):
            platform(x + i, rng.randint(3, 5), ground + 3 * (1 + i // 7 % 4), rng.choice((BRICK, SLAB)))

    def cave(x, w):
        for i in range(w):
            column(x + i, ground, rng.randint(5, 7) if 2 < i < w - 3 else 3)

    def arena(x, w):
        flat(x, w)
        for level, inset in ((4, 4), (8, 10)):
            platform(x + inset, 7, ground + level, SLAB)
            platform(x + w - inset - 7, 7, ground + level, SLAB)
        platform(x + w // 2 - 4, 8, ground + 11, BRICK)

    def ruins(x, w):
        flat(x, w)
        for i in range(4, w - 4, rng.randint(6, 9)):
            for h in range(rng.randint(1, 4)):
                g[ROWS - 1 - ground - h][x + i] = PILLAR
            platform(x + i - 1, 3, ground + 8, BRICK)

    x = 0
    flat(0, 24)  # calm start around the spawn point
    x, bag = 24, []
    while x < cols:
        if not bag:  # deal every kind of section once before repeating any
            bag = [(flat, 10, 20), (hills, 30, 60), (pits, 30, 55), (climb, 30, 50), (cave, 25, 50), (arena, 40, 50), (ruins, 25, 45)]
            rng.shuffle(bag)
        part, lo, hi = bag.pop()
        w = min(rng.randint(lo, hi), cols - x)
        (part if w >= 25 else flat)(x, w)
        x += w
    for r in range(ROWS):
        g[r][0] = g[r][cols - 1] = BRICK
    return g


def paint(g, seed=1):
    """Picks a tile for every solid cell, depending on what is above and below it."""
    rng = random.Random(seed)
    at = lambda r, c: g[r][c] if 0 <= r < ROWS else BRICK
    out = [[None] * len(g[0]) for _ in g]
    for r, row in enumerate(g):
        for c, kind in enumerate(row):
            if kind == SLAB:
                out[r][c] = IRON_GRATE
            elif kind == PILLAR:
                out[r][c] = PILLAR_BASE if at(r + 1, c) != PILLAR else PILLAR_MID if at(r - 1, c) == PILLAR else PILLAR_TOP
            elif kind == BRICK and at(r - 1, c) != BRICK:
                out[r][c] = HELL_FLOOR
            elif kind == BRICK:
                out[r][c] = rng.choices((HELL_BRICK, HELL_BRICK_CRACKED, HELL_BRICK_EMBER), (80, 14, 6))[0]
    return out


if __name__ == "__main__":
    cols = int(sys.argv[1]) if len(sys.argv) > 1 else 2000
    here = os.path.dirname(os.path.abspath(__file__))
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, "..", "resource", "level", "long")
    seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    grid = paint(build(cols, seed), seed)
    os.makedirs(os.path.join(out, "rooms"), exist_ok=True)
    with open(os.path.join(out, "level.geo"), "w", newline="\n") as f:
        f.write("\n".join("".join("%s;" % (t or "") for t in row) for row in grid))
    with open(os.path.join(out, "level.json"), "w", newline="\n") as f:
        json.dump({"backgroundParallax": "background_parallax.json", "geometry": "level.geo",
                   "foregroundParallax": "foreground_parallax.json",
                   "playerStart": {"posX": 1.75, "posY": -0.7},
                   "bounds": {"left": -1, "right": cols + 2, "bottom": 0, "top": ROWS + 2},  # a bit larger than the grid
                   "rooms": ["rooms/1.json"]}, f, indent=2)
    for name, layers in (("background", BACKGROUND), ("foreground", FOREGROUND)):
        with open(os.path.join(out, name + "_parallax.json"), "w", newline="\n") as f:
            json.dump(layers, f, indent=2)
    spawn = [{"posX": 1.0, "posY": 0.0, "entityId": 500, "spawnDelay": 0.5 + i} for i in range(2)]
    with open(os.path.join(out, "rooms", "1.json"), "w", newline="\n") as f:
        json.dump({"bounds": {"left": 0, "right": cols - 1, "bottom": 0, "top": ROWS - 1},
                   "triggers": [{"bounds": {"left": 12, "right": 14, "bottom": 0, "top": 18},
                                 "actions": [{"type": "startRoom"}]}],
                   "waves": [{"spawnDelay": 2.0, "minEnemiesAliveForNext": 0, "spawns": spawn}] * 2}, f, indent=4)
    print("%d x %d cells, %d tiles -> %s" % (cols, ROWS, sum(t is not None for r in grid for t in r), os.path.normpath(out)))
