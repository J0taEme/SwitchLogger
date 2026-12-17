#!/usr/bin/env python3
"""Refaz as imagens do README (imagens/lista*.png e jogo*.png) rodando o app no PC com a imitacao do libnx de teste/,
com jogos inventados. Precisa de g++ e Pillow. Uso: python ferramentas/gerar_imagens.py"""
import datetime, os, random, shutil, struct, subprocess, tempfile
from PIL import Image

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
JOGOS = [
    ("Aventura no Vale", "Valley Adventure", "2026-12-16", "2026-08-19", 2578, 35, 33),
    ("Pão de Queijo Quest", "Cheese Bread Quest", "2026-12-14", "2026-09-02", 1426, 22, 22),
    ("Ilha do Farol", "Lighthouse Island", "2026-12-12", "2026-10-11", 667, 12, 12),
    ("Xadrez Relâmpago", "Blitz Chess", "2026-12-10", "2026-11-20", 293, 6, 6),
    ("Voo do Beija-Flor", "Hummingbird Flight", "2026-12-10", "2026-11-28", 207, 5, 5),
    ("Estrelas de Papel", "Paper Stars", "2026-12-09", "2026-10-03", 628, 15, 15),
    ("Detetive Capivara", "Detective Capybara", "2026-12-08", "2026-11-01", 466, 9, 9),
    ("Corrida das Nuvens", "Cloud Race", "2026-12-06", "2026-08-30", 1664, 28, 28),
    ("Robô Jardineiro", "Gardener Robot", "2026-12-04", "2026-10-20", 496, 10, 10),
    ("Trem da Meia-Noite", "Midnight Train", "2026-11-19", "2026-11-05", 103, 3, 3),
    ("Fazenda da Lua", "Moon Farm", "2026-10-02", "2026-09-12", 150, 4, 4),
]
IDS = [0x0100000000100000 + i * 0x100000 for i in range(len(JOGOS))]

def dia(s): return (datetime.date.fromisoformat(s) - datetime.date(1970, 1, 1)).days
def ev(t, acao, h): return struct.pack("<III4B", t >> 32, t & 0xFFFFFFFF, 0, 1, 5, 0, acao) + bytes(16) + struct.pack("<QQQ", h, h, h - 10**9)

def eventos():
    rnd = random.Random(7)
    ses = []
    for (_, _, ultimo, primeiro, total, n, distintos), t in zip(JOGOS, IDS):
        d0, d1 = dia(primeiro), dia(ultimo)
        dias = sorted(rnd.sample(range(d0, d1), distintos - 1) + [d1])
        dias += rnd.sample(dias, n - distintos)
        dias.sort()
        pesos = [rnd.uniform(0.5, 2) for _ in dias]
        mins = [max(5, round(total * p / sum(pesos))) for p in pesos]
        for i, (d, m) in enumerate(zip(dias, mins)):
            repetido = i + 1 < len(dias) and dias[i + 1] == d or i and dias[i - 1] == d
            hora = (9 + rnd.randrange(3) if repetido and i + 1 < len(dias) and dias[i + 1] == d else 15 + rnd.randrange(6)) * 3600 + rnd.randrange(60) * 60
            ses.append((d * 86400 + hora, t, m))
    out = []
    for h, t, m in sorted(ses):
        out += [ev(t, 0, h), ev(t, 2, h), ev(t, 3, h + m * 60), ev(t, 1, h + m * 60)]
    return out

def main():
    tmp = tempfile.mkdtemp(); exe = tmp + "/app"; sd = tmp + "/sd"
    src = [f"{RAIZ}/source/{f}" for f in ("main.cpp", "registro.cpp", "tela.cpp", "arquivos.cpp", "imagem.cpp", "fonte_dados.cpp", "icones.cpp", "icones_dados.cpp")]
    subprocess.run(["g++", "-std=gnu++17", "-O1", "-fno-rtti", "-fno-exceptions", f'-DRAIZ="{sd}"', f'-DTITULOS="{tmp}/nada.txt"',
                    f"-I{RAIZ}/teste", f"-I{RAIZ}/source", *src, f"{RAIZ}/teste/imitacao.cpp", "-o", exe], check=True)
    evs = eventos()
    open(tmp + "/log", "wb").write(struct.pack("<II", 0, len(evs)) + b"".join(evs))
    for sufixo, idioma, k in (("", "pt-BR", 0), ("-en", "en-US", 1)):
        shutil.rmtree(sd, ignore_errors=True); os.makedirs(sd + "/switchlogger")
        open(sd + "/switchlogger/nomes.txt", "w").write("".join(f"{t:016X} {j[k]}\n" for t, j in zip(IDS, JOGOS)))
        for nome, teclas in (("lista", ""), ("jogo", "a")):
            ppm = f"{tmp}/{nome}.ppm"
            subprocess.run([exe], check=True, env={**os.environ, "TZ": "UTC", "DADOS": tmp + "/log", "TECLAS": teclas, "FOTO": ppm, "IDIOMA": idioma})
            Image.open(ppm).save(f"{RAIZ}/imagens/{nome}{sufixo}.png", optimize=True)
    shutil.rmtree(tmp)

main()
