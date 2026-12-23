#!/usr/bin/env python3
"""Run a ROM in a libretro core without a window, press buttons and save pictures.

  tools/emu_test.py rom.bin out-dir "D D A shot:books w60 ..." [--sram file] [--core genesis_plus_gx_libretro.dylib]

Steps: U D L R A B C S(tart) X Y Z press a button (4 frames down, 8 up; 3D = three times); hD:40 holds D for 40 frames;
Only the standard library is used, so an Intel core runs on an Apple Silicon Mac with: arch -x86_64 /usr/bin/python3 ...
wN waits N frames; still waits until the picture stops changing; shot:NAME saves out-dir/NAME.png.
"""
import argparse
import ctypes as C
import re
import struct
import zlib
from pathlib import Path

# RetroPad numbers of the Mega Drive buttons in Genesis Plus GX
PAD = dict(U=4, D=5, L=6, R=7, S=3, A=1, B=0, C=8, X=10, Y=9, Z=11)


class Core:
    def __init__(self, path, rom, pad6=False):
        self.k = k = C.CDLL(str(path))
        self.held, self.frame, self.frames, self.fmt = set(), None, 0, 0
        env = C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p)(self._env)
        vid = C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)(self._video)
        snd = C.CFUNCTYPE(None, C.c_int16, C.c_int16)(lambda a, b: None)
        batch = C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)(lambda p, n: n)
        poll = C.CFUNCTYPE(None)(lambda: None)
        inp = C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)(lambda port, dev, i, id_: int(port == 0 and id_ in self.held))
        self.keep = [env, vid, snd, batch, poll, inp, C.create_string_buffer(b".")]
        k.retro_set_environment(env); k.retro_set_video_refresh(vid); k.retro_set_audio_sample(snd)
        k.retro_set_audio_sample_batch(batch); k.retro_set_input_poll(poll); k.retro_set_input_state(inp)
        k.retro_init()

        class Info(C.Structure):
            _fields_ = [("path", C.c_char_p), ("data", C.c_void_p), ("size", C.c_size_t), ("meta", C.c_char_p)]
        data = Path(rom).read_bytes()
        self.data = C.create_string_buffer(data, len(data))
        info = Info(str(rom).encode(), C.cast(self.data, C.c_void_p), len(data), None)
        if not k.retro_load_game(C.byref(info)):
            raise SystemExit("the core refused the ROM")
        k.retro_get_memory_data.restype = C.c_void_p
        k.retro_get_memory_size.restype = C.c_size_t

    def _env(self, cmd, data):
        if cmd == 10:
            self.fmt = C.cast(data, C.POINTER(C.c_int))[0]
            return True
        if cmd in (9, 31):                      # system and save folders
            C.cast(data, C.POINTER(C.c_char_p))[0] = C.cast(self.keep[6], C.c_char_p)
            return True
        return False

    def _video(self, data, w, h, pitch):
        if data:
            size = 4 if self.fmt == 1 else 2
            self.frame = (w, h, b"".join(C.string_at(data + y * pitch, w * size) for y in range(h)))

    def run(self, n=1):
        for _ in range(n):
            self.k.retro_run()
            self.frames += 1

    def save(self, path):
        w, h, raw = self.frame
        if self.fmt == 1:
            px = [(v >> 16 & 255, v >> 8 & 255, v & 255) for v in struct.unpack(f"<{w * h}I", raw)]
        else:
            px = [((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31) for v in struct.unpack(f"<{w * h}H", raw)]
        rows = b"".join(b"\0" + bytes(c for p in px[y * w:y * w + w] for c in p) for y in range(h))
        chunk = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
        Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                               + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))

    def still(self, limit=400, need=14):
        same, start = 0, self.frames
        while same < need and self.frames - start < limit:
            old = self.frame
            self.run()
            same = same + 1 if old == self.frame and any(self.frame[2]) else 0
        return self.frames - start - same

    def sram(self, put=None):
        n = self.k.retro_get_memory_size(0)
        p = self.k.retro_get_memory_data(0)
        if put is not None and p:
            C.memmove(p, put, len(put))          # n is 0 while the RAM is still empty
        return C.string_at(p, n) if p and n else b""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("rom", type=Path); ap.add_argument("out", type=Path); ap.add_argument("steps")
    ap.add_argument("--sram", type=Path)
    ap.add_argument("--core", type=Path, default=Path.home() / "Library/Application Support/RetroArch/cores/genesis_plus_gx_libretro.dylib")
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    c = Core(a.core, a.rom)
    c.run(1)
    if a.sram and a.sram.exists():
        c.sram(a.sram.read_bytes())
    for s in a.steps.split():
        m = re.fullmatch(r"w(\d+)|h([A-Z]):(\d+)|(\d*)([UDLRSABCXYZ])", s)
        if m and m[1]:
            c.run(int(m[1]))
        elif s == "still":
            print(f"still after {c.still()} frames")
        elif s.startswith("shot:"):
            c.save(a.out / f"{s[5:]}.png")
        elif m and m[2]:
            c.held = {PAD[m[2]]}; c.run(int(m[3])); c.held = set(); c.run(2)
        elif m:
            for _ in range(int(m[4] or 1)):
                c.held = {PAD[m[5]]}; c.run(4); c.held = set(); c.run(8)
        else:
            raise SystemExit(f"unknown step {s}")
    if a.sram:
        a.sram.write_bytes(c.sram())


if __name__ == "__main__":
    main()
