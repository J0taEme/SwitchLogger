#!/usr/bin/env python3
"""Gera source/fonte_dados.cpp a partir da fonte Roboto (precisa de Pillow e fontTools).
Uso: python gerar_fonte.py Roboto.ttf ../source/fonte_dados.cpp"""
import sys
from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

ttf, saida = sys.argv[1:3]
cmap = TTFont(ttf).getBestCmap()
faixas = [(0x20, 0x7E), (0xA1, 0x17F), (0x386, 0x3CE), (0x401, 0x45F), (0x1E9E, 0x1E9E),
          (0x2013, 0x2014), (0x2018, 0x201E), (0x2022, 0x2022), (0x2026, 0x2026), (0x2122, 0x2122)]
cps = [c for a, b in faixas for c in range(a, b + 1) if c in cmap and c != 0xAD]
out = ['#include "tela.hpp"', '']
for nome, tam, peso in (("Texto", 23, 400), ("Titulo", 30, 600)):
    f = ImageFont.truetype(ttf, tam)
    try:
        f.set_variation_by_axes([{b"Weight": peso, b"Width": 100}.get(e["name"], e["default"])
                                 for e in f.get_variation_axes()])
    except OSError:
        pass
    bits, glifos = bytearray(), []
    sub = f.getmetrics()[0]
    for c in cps:
        x0, y0, x1, y1 = f.getbbox(chr(c))
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        pos = len(bits)
        if w and h:
            im = Image.new("L", (w, h))
            ImageDraw.Draw(im).text((-x0, -y0), chr(c), font=f, fill=255)
            v = [(p + 8) // 17 for p in im.tobytes()]
            v += [0] * (len(v) % 2)
            bits += bytes(v[i] << 4 | v[i + 1] for i in range(0, len(v), 2))
        glifos.append((c, pos, w, h, x0, y0, round(f.getlength(chr(c)))))
    out.append(f"static const Glifo glifos{nome}[] = {{")
    out += ["{%s}," % ",".join(map(str, g)) for g in glifos]
    out.append(f"}};\nstatic const uint8_t bits{nome}[] = {{")
    out += [",".join(map(str, bits[i:i + 32])) + "," for i in range(0, len(bits), 32)]
    out.append(f"}};\nconst Fonte fonte{nome} = {{glifos{nome}, {len(glifos)}, bits{nome}, {sub}}};\n")
    print(nome, len(glifos), "glifos", len(bits), "bytes")
open(saida, "w").write("\n".join(out))
