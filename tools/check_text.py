#!/usr/bin/env python3
"""Read the packed text back the way the program does and compare it with the source; also check the program's limits."""
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import gen_text as g
from gen_font import compose, load

FONT = {c: len(a[0]) for c, a in compose(load(g.ROOT / "tools/font.txt")).items()}


def lines(s, width=255):
    n, i = 0, 0
    while i < len(s):
        w, space, j = 0, i, i
        while j < len(s):
            if s[j] == " ":
                space = j
            w += FONT[ord(s[j])] + 1
            if w > width + 1 and space > i:
                break
            j += 1
        i = space + 1 if j < len(s) else j
        n += 1
    return n


for lang in ("en", "pt"):
    d = g.ROOT / f"res/text-{lang}"
    f = {n: (d / f"{n}.bin").read_bytes() for n in ("lex", "verses", "chap", "words", "post")}
    h = {a: int(b) for a, b in re.findall(r"#define (\w+) (\d+)", (d / "text.h").read_text())}
    books = g.kjv(g.ROOT / "king_james_bible.txt") if lang == "en" else g.acf(g.ROOT / "acf_clean.json")
    src = [g.join(g.TOKEN.findall(v)) for b in books for c in b for v in c]

    def string(t, bases, i):
        return struct.unpack_from(">I", t, i // 256 * 4)[0] + struct.unpack_from(">H", t, bases * 4 + i * 2)[0]

    out, p, v = [], 0, f["verses"]
    while p < len(v):
        n = v[p]; p += 1
        if n == 255:
            n = struct.unpack_from(">H", v, p)[0]; p += 2
        end, s, glue = p + n, "", True
        while p < end:
            t = v[p]; p += 1
            if t >= h["LEX_SINGLE"]:
                t = h["LEX_SINGLE"] + (t - h["LEX_SINGLE"]) * 256 + v[p]; p += 1
            a = string(f["lex"], h["LEX_BASES"], t); k = f["lex"][a]
            s += ("" if glue or k & 0x40 else " ") + f["lex"][a + 1:a + 1 + (k & 63)].decode("latin-1")
            glue = bool(k & 0x80)
        out.append(s)
    assert out == src, "the text does not match"
    # postings: every word against a plain scan
    where = {}
    for i, s in enumerate(src):
        for w in set(re.findall("[A-Z0-9]+", g.plain(s))):
            where.setdefault(w, []).append(i)
    for i in range(h["WORD_COUNT"]):
        a = string(f["words"], h["WORD_BASES"], i)
        w = f["words"][a:f["words"].index(b"\0", a)].decode()
        q = struct.unpack_from(">I", f["post"], i * 4)[0]
        n, q, x, got = struct.unpack_from(">H", f["post"], q)[0], q + 2, -1, []
        for _ in range(n):
            e = f["post"][q]; q += 1
            if e & 0x80:
                e = (e & 0x7F) << 8 | f["post"][q]; q += 1
            x += e + 1
            got.append(x)
        assert got == where.pop(w), w
    assert not where
    most = max((sum(lines(f"{i + 1} {v}") for i, v in enumerate(c)), b, k + 1) for b, bk in enumerate(books) for k, c in enumerate(bk))
    assert most[0] <= 720 and max(map(len, src)) < 630
    print(f"{lang}: {len(out)} verses and {h['WORD_COUNT']} search words match the source; longest chapter {most[0]} lines")
