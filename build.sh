#!/bin/sh
# Builds bible-kjv.bin (King James Version) and biblia-acf.bin (Almeida Corrigida Fiel).
# Needs SGDK 2.x with an m68k-elf GCC (GDK=folder, default ~/SGDK) and Python 3; "./build.sh pics" also converts art/*.png again
# (Pillow, NumPy and Java). Usage: ./build.sh [pics] [en|pt]
set -e
cd "$(dirname "$0")"
GDK="${GDK:-$HOME/SGDK}"; export GDK
langs="en pt"
for a in "$@"; do case $a in pics) python3 tools/gen_pictures.py;; en|pt) langs=$a;; *) sed -n 2,4p "$0"; exit 1;; esac; done
python3 tools/gen_font.py
for l in $langs; do
    python3 tools/gen_text.py --lang $l
    flags="-fexec-charset=ISO-8859-1"; name=bible-kjv
    [ $l = pt ] && { flags="$flags -DLANG_PT"; name=biblia-acf; }
    rm -rf out
    make -s -f "$GDK/makefile.gen" EXTRA_FLAGS="$flags" release
    cp out/rom.bin $name.bin
    ls -l $name.bin
    [ "$(wc -c < $name.bin)" -le 4194304 ] || { echo "$name.bin is larger than 4 MB"; exit 1; }
done
