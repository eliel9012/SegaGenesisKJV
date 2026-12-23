#!/usr/bin/env python3
"""Draw the home screen picture: a navy leather Bible cover with a gilt frame and title (320x224).

The result is committed as art/cover-en.png and art/cover-pt.png, so a normal build does not need this script.
Needs Pillow, numpy and the Cinzel font (SIL Open Font License): --font path/to/Cinzel.ttf
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H, S = 320, 224, 4
TEXT = {"pt": ("BÍBLIA", "SAGRADA", 78), "en": ("HOLY BIBLE", "KING JAMES VERSION", 98)}


def leather():
    rng = np.random.default_rng(1998)
    n = sum(np.asarray(Image.fromarray(rng.random((H // k + 2, W // k + 2)).astype("f4")).resize((W, H), 3)) * a
            for k, a in ((2, .5), (5, .3), (24, .5)))
    n = (n - n.mean()) / n.std()
    y, x = np.mgrid[0:H, 0:W]
    vig = 1.12 - 0.55 * (((x - W / 2) / W * 1.7) ** 2 + ((y - H / 2) / H * 1.7) ** 2)
    base = np.array([16, 30, 74])[None, None] * vig[..., None] * (1 + n[..., None] * .07)
    return Image.fromarray(base.clip(0, 255).astype("u1"))


def gild(img, mask):
    """Press a mask (S times larger) into the leather as gold, lit from above."""
    m = mask.resize((W, H), Image.LANCZOS)
    y = np.linspace(0, 1, H)[:, None]
    band = .5 + .5 * np.sin(y * 26 + np.linspace(0, 5, W)[None])
    gold = np.stack([196 + 56 * band, 148 + 62 * band, 60 + 66 * band], -1).astype("u1")
    dark = Image.new("RGB", (W, H), (4, 8, 26))
    img.paste(dark, (1, 1), m)
    img.paste(Image.fromarray(gold), (0, 0), m)


def main():
    ap = argparse.ArgumentParser()
    root = Path(__file__).resolve().parent.parent
    ap.add_argument("--font", required=True)
    ap.add_argument("--lang", choices=TEXT, default="en")
    a = ap.parse_args()
    img = leather()
    m = Image.new("L", (W * S, H * S), 0)
    d = ImageDraw.Draw(m)

    def box(i, r, w):
        d.rounded_rectangle([i * S, i * S, (W - i) * S - 1, (H - i) * S - 1], r * S, outline=255, width=w * S)

    box(12, 7, 2)
    box(17, 4, 1)
    # corner scrolls: two volutes that spring from the corner, mirrored on the diagonal
    c = Image.new("L", (60 * S, 60 * S), 0)
    cd = ImageDraw.Draw(c)

    def stroke(pts, w0, w1):
        for i, (x, y) in enumerate(pts):
            r = (w0 + (w1 - w0) * i / len(pts)) / 2
            for px, py in ((x, y), (y, x)):
                cd.ellipse([(px - r) * S, (py - r) * S, (px + r) * S, (py + r) * S], fill=255)

    def volute(cx, cy, r0, a0, turns, w0, w1):
        t = np.linspace(0, 1, 400)
        r, a = r0 * (1 - t) ** .8 + 1.2, np.radians(a0 + 360 * turns * t)
        stroke(list(zip(cx + r * np.cos(a), cy + r * np.sin(a))), w0, w1)
        return cx + (r0 + 1.2) * np.cos(np.radians(a0)), cy + (r0 + 1.2) * np.sin(np.radians(a0))

    def bezier(p0, p1, p2, w0, w1):
        t = np.linspace(0, 1, 200)
        stroke([((1 - u) ** 2 * p0[0] + 2 * u * (1 - u) * p1[0] + u * u * p2[0],
                 (1 - u) ** 2 * p0[1] + 2 * u * (1 - u) * p1[1] + u * u * p2[1]) for u in t], w0, w1)

    x, y = volute(30, 12, 7.5, 180, 1.6, 2.6, 2.0)          # big curl, along the top edge
    bezier((5, 5), (x - 1, y - 7), (x, y), 1.6, 2.6)
    bezier((26, 21), (40, 24), (52, 9), 3.2, .8)            # leaf that leaves the curl
    cd.polygon([(v * S, u * S) for v, u in ((11, 11), (18, 14), (22, 22), (14, 18))], fill=255)
    for fx in (0, 1):
        for fy in (0, 1):
            p = c
            p = p.transpose(Image.FLIP_LEFT_RIGHT) if fx else p
            p = p.transpose(Image.FLIP_TOP_BOTTOM) if fy else p
            m.paste(255, (fx * (W - 60 - 42) * S + 21 * S, fy * (H - 60 - 42) * S + 21 * S), p)

    def title(s, size, cy, track):
        f = ImageFont.truetype(a.font, size * S)
        try:
            f.set_variation_by_axes([700])
        except OSError:
            pass
        w = sum(f.getlength(ch) + track * S for ch in s) - track * S
        x = (W * S - w) / 2
        for ch in s:
            d.text((x, cy * S), ch, font=f, fill=255, anchor="ls")
            x += f.getlength(ch) + track * S

    one, two, rule = TEXT[a.lang]
    title(one, 38 if a.lang == "pt" else 29, 65, 3)
    title(two, 16 if a.lang == "pt" else 12, 84, 6 if a.lang == "pt" else 3)
    for sx in (-1, 1):                      # rules on each side of the second line
        x0 = W / 2 + sx * rule
        d.line([x0 * S, 78 * S, (x0 + sx * 34) * S, 78 * S], fill=255, width=2 * S)
        d.polygon([((x0 + sx * 34) * S, 75 * S), ((x0 + sx * 38) * S, 78 * S), ((x0 + sx * 34) * S, 81 * S)], fill=255)
    gild(img, m.filter(ImageFilter.GaussianBlur(S * .2)))
    out = root / f"art/cover-{a.lang}.png"
    img.save(out)
    print(f"Wrote: {out}")


if __name__ == "__main__":
    main()
