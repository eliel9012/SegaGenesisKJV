#!/usr/bin/env python3
"""Pack a whole Bible into the ROM: res/text-<lang>/*.bin (all numbers big-endian).

  --lang en  king_james_bible.txt (Project Gutenberg)     --lang pt  acf_clean.json (Almeida Corrigida Fiel)

A verse is a list of tokens (words and punctuation marks). The most used tokens take one byte, the others two:
  b < SINGLE -> token b, else token SINGLE + (b - SINGLE) * 256 + next byte.
lex.bin     per 256 tokens a u32 base; per token a u16 offset; then the strings: a byte (bits 0-5 length, bit 6 no space
            before, bit 7 no space after) and Latin-1 letters. Tokens are sorted by how often they are used.
verses.bin  per verse a length byte (255: a u16 follows) and its tokens
chap.bin    per chapter: u32 offset in verses.bin, u16 number of the first verse; one more entry closes the table
words.bin   search words (capitals, no accents) in order: u32 base per 256, u16 offsets, zero-ended strings
post.bin    per word a u32 offset; then a u16 count and the verses as differences (1 byte, or 0x80|high and low)
"""
import argparse
import collections
import json
import re
import struct
import unicodedata
from pathlib import Path

from gen_font import compose, load

ROOT = Path(__file__).resolve().parent.parent
TOKEN = re.compile(r"[A-Za-zÀ-ÖØ-öø-ÿ0-9]+(?:['-][A-Za-zÀ-ÖØ-öø-ÿ0-9]+)*'?|[^\sA-Za-zÀ-ÖØ-öø-ÿ0-9]")
AFTER = "([¿¡"                                  # glued to the next word; other marks are glued to the one before


def clean(s):
    s = unicodedata.normalize("NFC", s)
    for a, b in (("\u2019", "'"), ("\u2018", "'"), ("\u201c", '"'), ("\u201d", '"'), ("\u2014", " - "), ("\u2013", "-"), ("\u00a0", " ")):
        s = s.replace(a, b)
    return " ".join(s.split())


def kjv(path):
    t = path.read_text(encoding="utf-8-sig")
    t = t[t.index("*** START OF"):t.index("*** END OF")]
    t = t[t.rindex("The First Book of Moses: Called Genesis"):]
    books, chapter = [], None
    parts = re.split(r"(?<!\S)(\d+):(\d+)\s", t)
    for c, v, body in zip(parts[1::3], parts[2::3], parts[3::3]):
        c, v = int(c), int(v)
        if (c, v) == (1, 1):
            books.append([])
        if v == 1:
            assert c == len(books[-1]) + 1, (len(books), c, v)
            books[-1].append([])
        assert v == len(books[-1][-1]) + 1, (len(books), c, v)
        books[-1][-1].append(clean(body.split("\n\n\n")[0]))      # the title of the next book comes after blank lines
    return books


def acf(path):
    return [[[clean(v) for v in c] for c in b["chapters"]] for b in json.loads(path.read_text(encoding="utf-8-sig"))]


def plain(w):
    return "".join(c for c in unicodedata.normalize("NFD", w) if not unicodedata.combining(c)).upper()


def join(tokens):
    out, glue = "", True
    for t in tokens:
        mark = not t[0].isalnum()
        after = t in AFTER
        out += ("" if glue or (mark and not after and t != "-") else " ") + t
        glue = after
    return out


def strings(items):
    base, off, blob = [], [], b""
    for i, s in enumerate(items):
        if i % 256 == 0:
            base.append(len(blob))
        assert len(blob) - base[-1] < 65536
        off.append(len(blob) - base[-1])
        blob += s
    head = 4 * len(base) + 2 * len(off)
    return struct.pack(f">{len(base)}I{len(off)}H", *(b + head for b in base), *off) + blob, len(base)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lang", choices=("en", "pt"), required=True)
    lang = ap.parse_args().lang
    books = kjv(ROOT / "king_james_bible.txt") if lang == "en" else acf(ROOT / "acf_clean.json")
    out = ROOT / f"res/text-{lang}"
    out.mkdir(parents=True, exist_ok=True)
    verses = [v for b in books for c in b for v in c]
    toks = [TOKEN.findall(v) for v in verses]
    bad = [(v, join(t)) for v, t in zip(verses, toks) if join(t) != v]
    print(f"{len(books)} books, {sum(map(len, books))} chapters, {len(verses)} verses; spacing differs in {len(bad)}")
    for a, b in bad[:6]:
        i = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), 0)
        print("  ", repr(a[max(0, i - 15):i + 15]), repr(b[max(0, i - 15):i + 15]))
    freq = collections.Counter(t for v in toks for t in v)
    lex = [t for t, _ in freq.most_common()]
    single = next(s for s in range(255, 0, -1) if s + (256 - s) * 256 >= len(lex))
    num = {t: i for i, t in enumerate(lex)}

    def entry(t):
        mark = not t[0].isalnum()
        after = t in AFTER
        s = t.encode("latin-1")
        assert len(s) < 64
        return bytes([len(s) | (0x40 if mark and not after and t != "-" else 0) | (0x80 if after else 0)]) + s

    lexbin, lexbase = strings([entry(t) for t in lex])
    stream, chap, first = b"", [], 0
    chunks = []
    pos = 0
    it = iter(toks)
    for b in books:
        for c in b:
            chap.append((pos, first))
            for _ in c:
                e = b"".join(bytes([n]) if n < single else bytes([single + (n - single) // 256, (n - single) % 256]) for n in (num[t] for t in next(it)))
                e = (bytes([len(e)]) if len(e) < 255 else b"\xff" + struct.pack(">H", len(e))) + e
                chunks.append(e); pos += len(e); first += 1
    chap.append((pos, first))
    stream = b"".join(chunks)
    where = collections.defaultdict(list)
    for i, v in enumerate(toks):
        for w in {p for t in v if t[0].isalnum() for p in re.split(r"['-]", plain(t)) if p}:
            where[w].append(i)
    words = sorted(where)
    wordbin, wordbase = strings([w.encode("ascii") + b"\0" for w in words])
    post, off = bytearray(), []
    for w in words:
        off.append(4 * len(words) + len(post))
        post += struct.pack(">H", len(where[w]))
        last = -1
        for v in where[w]:
            d = v - last - 1
            last = v
            post += bytes([d]) if d < 128 else bytes([0x80 | d >> 8, d & 255])
    files = {"lex": lexbin, "verses": stream, "chap": b"".join(struct.pack(">IH", *c) for c in chap), "words": wordbin,
             "post": struct.pack(f">{len(off)}I", *off) + bytes(post)}
    for n, d in files.items():
        (out / f"{n}.bin").write_bytes(d)
    counts = [len(b) for b in books]
    (out / "text.h").write_text("/* Generated by tools/gen_text.py: do not edit. */\n"
        f"#define LEX_SINGLE {single}\n#define LEX_COUNT {len(lex)}\n#define LEX_BASES {lexbase}\n#define WORD_COUNT {len(words)}\n"
        f"#define WORD_BASES {wordbase}\n#define VERSES {len(verses)}\n#define CHAPTERS {len(chap) - 1}\n"
        f"#define BOOK_CHAPTERS {{ {', '.join(map(str, counts))} }}\n", encoding="ascii")
    print(f"tokens {len(lex)} ({single} in one byte), words {len(words)}; " + ", ".join(f"{n} {len(d)}" for n, d in files.items()) + f"; total {sum(map(len, files.values()))}")
    drawn = compose(load(ROOT / "tools/font.txt"))
    if missing := {c for t in lex for c in t if ord(c) not in drawn}:
        raise SystemExit(f"tools/font.txt has no glyph for {sorted(missing)}")
    print("letters:", "".join(sorted({c for t in lex for c in t if not (c.isascii() and c.isalnum())})), "| longest verse", max(map(len, verses)), "| widest chapter", max(len(c) for b in books for c in b))


if __name__ == "__main__":
    main()
