#!/usr/bin/env python3
"""Testes de uso, de ponta a ponta, com um registro inventado. Uso: python teste/uso.py"""
import os, shutil, struct, subprocess, sys, tempfile
AQUI = os.path.dirname(os.path.abspath(__file__)); T = tempfile.mkdtemp(); EXE = T + "/app"; SD = T + "/sd"
F = [os.path.join(AQUI, "..", "source", f) for f in ("main.cpp", "registro.cpp", "tela.cpp", "arquivos.cpp", "imagem.cpp", "fonte_dados.cpp", "icones.cpp", "icones_dados.cpp")]
open(T + "/titulos.txt", "w").write("0100000000AAA000 Jogo A\n0100000000BBB000 Jogo B\n")
subprocess.run(["g++", "-std=gnu++17", "-g", "-O1", "-fsanitize=address,undefined", "-Wall", "-Wextra", "-fno-rtti", "-fno-exceptions",
                f'-DRAIZ="{SD}"', f'-DTITULOS="{T}/titulos.txt"', "-I" + AQUI, *F, AQUI + "/imitacao.cpp", "-o", EXE], check=True)
A, B = 0x0100000000AAA000, 0x0100000000BBB000; D0 = 1790000000 // 86400 * 86400 + 43200
def ev(t, acao, h): return struct.pack("<III4B", t >> 32, t & 0xFFFFFFFF, 0, 1, 5, 0, acao) + bytes(16) + struct.pack("<QQQ", h, h, h - 10**9)
def ses(t, h, m): return [ev(t, 0, h), ev(t, 2, h), ev(t, 3, h + m * 60), ev(t, 1, h + m * 60)]
def rodar(evs, teclas, **env):
    open(T + "/log", "wb").write(struct.pack("<II", 0, len(evs)) + b"".join(evs))
    r = subprocess.run(EXE, env={**os.environ, "TZ": "UTC", "DADOS": T + "/log", "TECLAS": teclas, **env}, capture_output=True, text=True)
    assert r.returncode == 0 and not r.stderr, r.stderr[:2000]
M = SD + "/switchlogger/marcas.txt"
def marcas(): return open(M).read().split("\n")[:-1] if os.path.exists(M) else []
def zerar(): shutil.rmtree(SD, ignore_errors=True)
def linha(t, n, h, de=-2**31, ate=-2**31): return f"{t:016X} {de} {ate} {h} {n}"
log = ses(A, D0, 30) + ses(A, D0 + 86400, 60) + ses(B, D0 + 3 * 86400, 10)
D = lambda h: h // 86400
zerar(); rodar(log, "dyda+"); assert marcas() == [linha(A, 2, D0 + 86400)], marcas()
log2 = log + ses(A, D0 + 5 * 86400, 5)
rodar(log2, "ax"); assert marcas() == [linha(A, 2, D0 + 86400, D(D0 + 5 * 86400))], marcas()
rodar(log2, "a+dda"); assert marcas() == [], marcas()
rodar(log2, "ad+dda"); assert marcas() == [linha(A, 1, D0)], marcas()
rodar(log2[4:], "ax"); assert marcas() == [linha(A, 0, 0, D(D0 + 5 * 86400))], marcas()
zerar(); rodar(log, "dyda--ada"); assert marcas() == [], marcas()
igual = ses(A, D0, 1) + ses(A, D0, 1) + ses(A, D0, 1)
os.makedirs(SD + "/switchlogger", exist_ok=True); open(M, "w").write(linha(A, 2, D0) + "\n")
rodar(igual, "ax"); assert marcas() == [linha(A, 2, D0, D(D0))], marcas()
zerar(); os.makedirs(SD + "/switchlogger"); outro = "0100000000CCC000 5 6 7 1"
open(M + ".novo", "w").write(linha(A, 2, D0 + 86400)[:-2] + "\n" + outro + "\n")
rodar(log, "ax"); assert marcas() == [linha(B, 0, 0, D(D0 + 3 * 86400)), outro][0:0] + sorted([linha(A, 2, D0 + 86400), linha(B, 0, 0, D(D0 + 3 * 86400))]) + [outro], marcas()
zerar(); open(SD, "w").close(); rodar(log, "axyda+"); os.remove(SD)
rodar([], "+")
from PIL import Image
Z = 0x01007EF00011E000; CAP = SD + "/switchlogger/capas/%016X.jpg" % Z; logz = ses(Z, D0, 30)
os.makedirs(T + "/capas"); Image.radial_gradient("L").resize((256, 256)).convert("RGB").save(T + "/capas/%016X.jpg" % Z, quality=85)
orig = open(T + "/capas/%016X.jpg" % Z, "rb").read()
def foto(n, **e): rodar(logz, "+", FOTO=T + "/" + n, **e); return open(T + "/" + n, "rb").read()
zerar(); com = foto("com.ppm", CAPAS=T + "/capas"); assert open(CAP, "rb").read() == orig
e1 = os.stat(CAP); foto("c2.ppm", CAPAS=T + "/capas"); e2 = os.stat(CAP); assert (e1.st_ino, e1.st_mtime_ns) == (e2.st_ino, e2.st_mtime_ns), "regravou sem mudanca"
assert foto("sem.ppm") == com, "capa guardada nao apareceu"
os.remove(CAP); letra = foto("letra.ppm"); assert letra != com and not os.path.exists(CAP)
open(CAP, "wb").write(b"lixo" * 100); assert foto("l2.ppm") == letra
open(CAP, "wb").write(b"\xff" * 300000); assert foto("l3.ppm") == letra
assert sorted(os.listdir(SD + "/switchlogger/capas")) == ["%016X.jpg" % Z], os.listdir(SD + "/switchlogger/capas")
I = SD + "/switchlogger/idioma.txt"
def tela(n, teclas="+", **e): rodar(log, teclas, FOTO=T + "/" + n, **e); return open(T + "/" + n, "rb").read()
zerar(); pt = tela("pt.ppm"); assert not os.path.exists(I)
en = tela("en.ppm", IDIOMA="en-US"); assert en != pt
assert tela("pt2.ppm", IDIOMA="pt") == pt and tela("pt3.ppm", IDIOMA="ja") == en
assert tela("pt4.ppm", IDIOMA="pt-BR") == pt and not os.path.exists(I)
assert tela("troca.ppm", "l+") == en and open(I).read() == "en\n"
assert tela("fica.ppm", IDIOMA="pt-BR") == en
assert tela("volta.ppm", "r+", IDIOMA="pt-BR") == pt and open(I).read() == "pt\n"
open(I, "w").write("xx\n"); assert tela("ruim.ppm", IDIOMA="en-US") == en
for tc in ("aada+b", "ayb", "-ab"): rodar(log, "l" + tc + "+", IDIOMA="pt-BR")
def foto2(evs, n, teclas, **e):
    open(T + "/log", "wb").write(struct.pack("<II", 0, len(evs)) + b"".join(evs))
    r = subprocess.run(EXE, env={**os.environ, "TZ": "UTC", "DADOS": T + "/log", "TECLAS": teclas, "FOTO": T + "/" + n, "IDIOMA": "en-US", **e}, capture_output=True, text=True)
    assert r.returncode == 0 and not r.stderr, r.stderr[:2000]
    return open(T + "/" + n, "rb").read()
zerar()
assert foto2(log, "t1", "T600,190;") == foto2(log, "k1", "da"), "tocar numa linha abre o jogo"
assert foto2(log, "t2", "T50,690;") == foto2(log, "k2", "a"), "icone A do rodape"
assert foto2(log, "t3", "T165,690;") == foto2(log, "k3", "y"), "icone Y do rodape"
assert foto2(log, "t4", "aT330,320;") == foto2(log, "k4", "arr"), "aba de periodo"
muitos = sum((ses(A + (i << 12), D0 + i * 3600, 10 + i) for i in range(25)), [])
assert foto2(muitos, "t5", "D600,500,600,230;T600,140;") == foto2(muitos, "k5", "d" * 5 + "a"), "arrastar rola a lista"
assert foto2(muitos, "t6", "D1266,130,1266,640;T600,622;") == foto2(muitos, "k6", "d" * 24 + "a"), "barra de rolagem"
assert foto2(muitos, "t7", "D600,200,600,500;T600,140;") == foto2(muitos, "k7", "a"), "arrastar para cima do comeco nao passa do primeiro"
zerar(); rodar(log, "yT600,278;", IDIOMA="en-US"); assert marcas() == [], "um toque so escolhe a opcao"
rodar(log, "yT600,278;T600,278;", IDIOMA="en-US"); assert marcas() == [linha(B, 1, D0 + 3 * 86400)], marcas()
DES = {"DESINSTALADOS": "%016X" % A}
zerar(); rodar(log, "yda", **DES); assert marcas() == [linha(B, 1, D0 + 3 * 86400)], "a lista padrao so tem os instalados"
zerar(); rodar(log, "-yda", **DES); assert marcas() == [linha(A, 2, D0 + 86400)], "no segundo '-' (nao instalados) so o A aparece"
zerar(); rodar(log, "---yda", **DES); assert marcas() == [linha(B, 1, D0 + 3 * 86400)], "tres '-' voltam aos instalados"
rodar(log, "--ada", **DES); assert marcas() == [], "restaurar pela lista de apagados"
zerar(); assert foto2(log, "v0", "") != foto2(log, "v1", "-", DESINSTALADOS="%016X" % A) != foto2(log, "v2", "--") != foto2(log, "v3", "---")
assert foto2(log, "v4", "") == foto2(log, "v5", "---"), "o ciclo fecha"
os.makedirs(T + "/capas25")
for i in range(25): Image.radial_gradient("L").resize((256, 256)).convert("RGB").save(T + "/capas25/%016X.jpg" % (A + (i << 12)), quality=85)
zerar(); rodar(muitos, "u" * 160, CAPAS=T + "/capas25")
assert len(os.listdir(SD + "/switchlogger/capas")) == 25, os.listdir(SD + "/switchlogger/capas")
shutil.rmtree(T); print("todos os testes de uso passaram")
