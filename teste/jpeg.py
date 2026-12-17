#!/usr/bin/env python3
"""Compara o decodificador com o Pillow e o ataca com arquivos corrompidos. Uso: python teste/jpeg.py"""
import io, os, random, subprocess, tempfile
from PIL import Image, ImageChops, ImageDraw, ImageStat
A = os.path.dirname(os.path.abspath(__file__)); T = tempfile.mkdtemp()
open(T + "/m.cpp", "w").write(r'''
#include "../source/imagem.hpp"
#include <cstdio>
#include <cstdlib>
int main(){ uint32_t n; long ok=0,tot=0; while(fread(&n,4,1,stdin)==1){ uint8_t*b=(uint8_t*)malloc(n?n:1); if(fread(b,1,n,stdin)!=n) return 1;
 Imagem i=lerJpeg(b,n); free(b); Imagem p=reduzir(i,48,48); tot++; ok+=!i.vazia(); if(getenv("SAIDA")){ fwrite(&i.larg,4,1,stdout); fwrite(&i.alt,4,1,stdout); fwrite(i.px.data(),4,i.px.size(),stdout);} }
 fprintf(stderr,"%ld %ld",ok,tot); }'''.replace("../source/", os.path.join(A, "..", "source") + "/"))
subprocess.run(["g++", "-std=gnu++17", "-O1", "-g", "-fsanitize=address,undefined,float-cast-overflow", T + "/m.cpp", A + "/../source/imagem.cpp", "-o", T + "/j"], check=True)
def rodar(l, saida=False):
    r = subprocess.run(T + "/j", input=b"".join(len(x).to_bytes(4, "little") + x for x in l), capture_output=True, env={**os.environ, **({"SAIDA": "1"} if saida else {})})
    assert r.returncode == 0 and b"rror" not in r.stderr, r.stderr[:3000]
    return r.stdout, r.stderr.decode()
random.seed(3); im = Image.new("RGB", (256, 256), "#24507a"); d = ImageDraw.Draw(im)
for _ in range(60):
    x, y = random.randrange(256), random.randrange(256); d.ellipse((x, y, x + random.randrange(5, 90), y + random.randrange(5, 90)), fill=tuple(random.randrange(256) for _ in range(3)))
amostras = []
for nome, i, k in [("4:4:4", im, dict(subsampling=0)), ("4:2:2", im, dict(subsampling=1)), ("4:2:0", im, dict(subsampling=2)), ("reinicio", im, dict(subsampling=2, restart_marker_blocks=5)),
                   ("otimizado", im, dict(optimize=True)), ("cinza", im.convert("L"), {}), ("173x91", im.resize((173, 91)), {}), ("qualidade 30", im, dict(quality=30)), ("qualidade 100", im, dict(quality=100))]:
    b = io.BytesIO(); i.save(b, "JPEG", **{"quality": 90, **k}); b = b.getvalue(); amostras.append(b)
    o, _ = rodar([b], True); w, h = int.from_bytes(o[:4], "little"), int.from_bytes(o[4:8], "little"); assert (w, h) == i.size, (nome, w, h)
    e = sum(ImageStat.Stat(ImageChops.difference(Image.frombytes("RGBA", (w, h), o[8:]).convert("RGB"), Image.open(io.BytesIO(b)).convert("RGB"))).mean) / 3
    print(f"{nome}: diferenca media {e:.2f} de 255"); assert e < 3
b = io.BytesIO(); im.save(b, "JPEG", progressive=True); assert rodar([b.getvalue()])[1].startswith("0 "); amostras.append(b.getvalue())
ruins = [b"", b"\xff\xd8", b"\xff" * 5000]
for _ in range(int(os.environ.get("N", 6000))):
    x = bytearray(random.choice(amostras)); m = random.random()
    if m < .3: x = x[:random.randrange(len(x))]
    for _ in range(random.randrange(0, 12)):
        if x: x[random.randrange(min(len(x), 700) if random.random() < .7 else len(x))] = random.choice([0, 255, 1, 17, 34, random.randrange(256)])
    ruins.append(bytes(x))
for i in range(0, len(ruins), 500): rodar(ruins[i:i + 500])
print(len(ruins), "arquivos corrompidos sem falha")
