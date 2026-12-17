#!/usr/bin/env python3
"""Gera romfs/titulos.txt, usado para dar nome a jogos que nao estao mais instalados.
Uso: python ferramentas/gerar_titulos.py [arquivo.json ...]
Sem argumentos, baixa as listas publicas do projeto blawar/titledb."""
import json
import os
import re
import sys
import urllib.request

BASE = "https://raw.githubusercontent.com/blawar/titledb/master/"
LISTAS = ("US.en.json", "GB.en.json")
DESTINO = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "romfs", "titulos.txt")

def legivel(nome):
    return all(ord(c) < 0x460 or 0x2010 <= ord(c) <= 0x2122 for c in nome)

def main():
    nomes = {}
    for fonte in sys.argv[1:] or LISTAS:
        if os.path.isfile(fonte):
            with open(fonte, encoding="utf-8") as f:
                dados = json.load(f)
        else:
            print("baixando", fonte)
            with urllib.request.urlopen(BASE + fonte, timeout=120) as r:
                dados = json.load(r)
        for e in dados.values():
            if not isinstance(e, dict):
                continue
            tid, nome = str(e.get("id") or "").upper(), e.get("name")
            if not re.fullmatch(r"[0-9A-F]{13}000", tid) or int(tid[12], 16) % 2 or not nome:
                continue
            nome = " ".join(str(nome).split())
            if legivel(nome):
                nomes.setdefault(tid, nome)
    if not nomes:
        sys.exit("nenhum titulo encontrado; o formato da lista pode ter mudado.")
    os.makedirs(os.path.dirname(DESTINO), exist_ok=True)
    with open(DESTINO, "w", encoding="utf-8", newline="\n") as f:
        for tid in sorted(nomes):
            f.write(f"{tid} {nomes[tid]}\n")
    print(len(nomes), "titulos,", os.path.getsize(DESTINO) // 1024, "KB")

if __name__ == "__main__":
    main()
