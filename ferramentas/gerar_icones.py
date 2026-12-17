#!/usr/bin/env python3
"""Gera source/icones_dados.cpp a partir dos icones do pacote "Free Controller & Key Prompts" (CC0, de Xelu).
Os icones sao reduzidos e recoloridos com a paleta Sweetie 16 do app (contorno, corpo e simbolo).
Uso: python gerar_icones.py "<pasta do pacote>/Switch" ../source/icones_dados.cpp   (precisa de Pillow)"""
import os, sys
from PIL import Image

TAM = 34
ICONES = {"A": "A", "B": "B", "X": "X", "Y": "Y", "+": "Plus", "-": "Minus", "L": "LB", "R": "RB", "ZL": "LT", "ZR": "RT"}
PARADAS = [(24, (0x1a, 0x1c, 0x2c)), (72, (0x56, 0x6c, 0x86)), (150, (0xf4, 0xf4, 0xf4))]

def cor(l):
    if l <= PARADAS[0][0]: return PARADAS[0][1]
    for (a, ca), (b, cb) in zip(PARADAS, PARADAS[1:]):
        if l <= b: return tuple(round(ca[i] + (cb[i] - ca[i]) * (l - a) / (b - a)) for i in range(3))
    return PARADAS[-1][1]

pasta, saida = sys.argv[1:3]
linhas = ['#include "icones.hpp"', "", "namespace {"]
for nome, arq in ICONES.items():
    im = Image.open(os.path.join(pasta, f"Switch_{arq}.png")).convert("RGBA").resize((TAM, TAM), Image.LANCZOS)
    px = []
    for r, g, b, a in im.get_flattened_data() if hasattr(im, "get_flattened_data") else im.getdata():
        c = cor(0.299 * r + 0.587 * g + 0.114 * b)
        px.append(c[0] | c[1] << 8 | c[2] << 16 | a << 24)
    ident = "i_" + arq
    linhas.append(f"const uint32_t {ident}[] = {{" + ",".join(f"0x{p:08x}" for p in px) + "};")
linhas += ["}  // namespace", "", "const IconeDado ICONES[] = {" + ", ".join(f'{{"{n}", i_{a}}}' for n, a in ICONES.items()) + "};",
           f"const int N_ICONES = {len(ICONES)};", ""]
open(saida, "w").write("\n".join(linhas))
