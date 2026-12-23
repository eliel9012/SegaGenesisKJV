#!/usr/bin/env python3
"""Convert the pictures to Mega Drive tiles: art/*.png -> res/pics/*.bin and src/pics.h.

Each picture is 320x224 with one palette of 15 colours (3 bits per channel) and at most TILES different tiles; the least
visible differences between tiles are merged to get there. What is under the title bar is not stored (the help bar moves).
Files (big-endian, aPLib): NN.t = tiles, NN.m = 32 bytes of palette and 40x28 map words (tile number, flips).
"""
import argparse
import concurrent.futures as cf
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image

TILES = 740
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 - .47
LEVEL = np.array([0, 52, 87, 116, 144, 172, 206, 255], float)     # what the console's DAC really puts out
ROOT = Path(__file__).resolve().parent.parent


def palette(px, n=15):
    """k-means on the picture, then the nearest console colours without repeats"""
    rng = np.random.default_rng(1)
    s = px[rng.choice(len(px), 9000, replace=False)]
    c = [s[0]]
    for _ in range(n - 1):
        d = np.min([((s - k) ** 2).sum(1) for k in c], 0)
        c.append(s[rng.choice(len(s), p=d ** .8 / (d ** .8).sum())])
    c = np.array(c)
    for _ in range(25):
        a = ((s[:, None] - c[None]) ** 2).sum(2).argmin(1)
        for i in range(n):
            if (a == i).any():
                c[i] = s[a == i].mean(0)
    lv = np.abs(c[..., None] - LEVEL).argmin(2)
    lv = np.unique(lv, axis=0)
    while len(lv) < n:                       # fill repeats with the colours that reduce the error most
        d = np.min([((s - LEVEL[k]) ** 2).sum(1) for k in lv], 0)
        cand = np.unique(np.abs(s[np.argsort(d)[-400:]][..., None] - LEVEL).argmin(2), axis=0)
        gain = [np.maximum(d - ((s - LEVEL[k]) ** 2).sum(1), 0).sum() for k in cand]
        best = cand[int(np.argmax(gain))]
        if max(gain) <= 0:
            break
        lv = np.vstack([lv, best])
    return lv[np.argsort(LEVEL[lv].sum(1))]


def convert(path, full):
    im = np.asarray(Image.open(path).convert("RGB"), float)
    if im.shape[:2] != (224, 320):
        im = np.asarray(Image.open(path).convert("RGB").resize((320, 240), Image.LANCZOS).crop((0, 8, 320, 232)), float)
    lv = palette(im.reshape(-1, 3))
    rgb = LEVEL[lv]
    d = im + np.tile(BAYER, (56, 80))[..., None] * 30
    ix = ((d[:, :, None] - rgb[None, None]) ** 2).sum(3).argmin(2) + 1
    pal = np.zeros((16, 3)); pal[1:1 + len(rgb)] = rgb
    cells = [(y, x) for y in range(28) for x in range(40) if full or not (y in (2, 3) and 1 <= x < 39)]
    t = np.array([ix[y * 8:y * 8 + 8, x * 8:x * 8 + 8] for y, x in cells])
    v = pal[t]                                                     # n,8,8,3
    # greedy merge: replace the tile that is closest to another one (any flip)
    n = len(t)
    low = lambda a: a.reshape(-1, 4, 2, 4, 2, 3).mean((2, 4)).reshape(len(a), -1)   # what the eye sees after dithering
    flips = [low(v), low(v[:, :, ::-1]), low(v[:, ::-1]), low(v[:, ::-1, ::-1])]
    dist = np.empty((4, n, n))
    for f in range(4):
        a, b = flips[0], flips[f]
        dist[f] = (a ** 2).sum(1)[:, None] + (b ** 2).sum(1)[None] - 2 * a @ b.T
    best, how = dist.min(0), dist.argmin(0)                        # tile i shown as tile j flipped
    best[np.arange(n), np.arange(n)] = np.inf
    alive, use, count = np.ones(n, bool), np.arange(n), np.ones(n)
    fl = np.zeros(n, int)
    kids = {i: [i] for i in range(n)}
    while alive.sum() > TILES:
        cost = best * count[:, None]
        i, j = np.unravel_index(cost.argmin(), cost.shape)
        for k in kids.pop(i):
            use[k] = j; fl[k] = fl[k] ^ how[i, j]; kids[j].append(k)
        count[j] += count[i]
        alive[i] = False
        best[i] = np.inf; best[:, i] = np.inf
    order = {int(o): n_ for n_, o in enumerate(np.flatnonzero(alive))}
    tiles = b"".join(bytes(int(r[c]) << 4 | int(r[c + 1]) for r in t[o] for c in range(0, 8, 2)) for o in order)
    m = np.zeros((28, 40), int)
    for k, (y, x) in enumerate(cells):
        m[y, x] = order[int(use[k])] | (0x800 if fl[k] & 1 else 0) | (0x1000 if fl[k] & 2 else 0)
    p = np.zeros(16, int)
    for i, (r, g, b) in enumerate(lv):
        p[i + 1] = r << 1 | g << 5 | b << 9
    return tiles, p.astype(">u2").tobytes() + m.astype(">u2").tobytes()


def preview(tiles, rec):
    p = np.frombuffer(rec[:32], ">u2"); m = np.frombuffer(rec[32:], ">u2").reshape(28, 40)
    rgb = np.stack([LEVEL[p >> 1 & 7], LEVEL[p >> 5 & 7], LEVEL[p >> 9 & 7]], 1).astype("u1")
    a = np.frombuffer(tiles, "u1"); a = np.stack([a >> 4, a & 15], 1).reshape(-1, 8, 8)
    out = np.zeros((224, 320), int)
    for y in range(28):
        for x in range(40):
            t = a[m[y, x] & 0x7ff]
            t = t[:, ::-1] if m[y, x] & 0x800 else t
            out[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = t[::-1] if m[y, x] & 0x1000 else t
    return Image.fromarray(rgb[out])


def job(a):
    src, name, full, out, prev = a
    parts = convert(src, full)
    size = 0
    for ext, data in zip("tm", parts):
        raw = out / f"{name}.{ext}.raw"
        raw.write_bytes(data)
        r = subprocess.run(["java", "-jar", str(Path.home() / "SGDK/bin/apj.jar"), "p", str(raw), str(out / f"{name}.{ext}"), "-s"], capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stdout + r.stderr)
        raw.unlink()
        size += (out / f"{name}.{ext}").stat().st_size
    if prev:
        preview(*parts).save(prev / f"{name}.png")
    return name, size


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--art", type=Path, default=ROOT / "art")
    ap.add_argument("--out", type=Path, default=ROOT / "res/pics")
    ap.add_argument("--preview", type=Path)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    if a.preview:
        a.preview.mkdir(parents=True, exist_ok=True)
    files = sorted(a.art.glob("*.png"))
    todo = [(f, f.stem, f.stem.startswith("cover"), a.out, a.preview) for f in files]
    with cf.ProcessPoolExecutor() as ex:
        r = list(ex.map(job, todo))
    print(f"{len(r)} pictures, {sum(s for _, s in r)} bytes")


if __name__ == "__main__":
    main()
