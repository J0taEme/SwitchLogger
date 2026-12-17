#!/usr/bin/env python3
"""Barra a compilacao se o codigo ganhar algum jeito de alterar o console. Uso: python teste/seguranca.py"""
import os, re, sys
F = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "source")
PERMITIDAS = set("""accountExit accountGetProfile accountInitialize accountProfileClose accountProfileGet appletMainLoop
framebufferBegin framebufferClose framebufferCreate framebufferEnd framebufferMakeLinear hidGetTouchScreenStates hidInitializeTouchScreen nacpGetLanguageEntry nsExit
nsGetApplicationControlData nsInitialize nsIsAnyApplicationEntityInstalled nwindowGetDefault padConfigureInput padGetButtons padGetButtonsDown
padInitializeDefault padUpdate pdmqryExit pdmqryGetAvailablePlayEventRange pdmqryInitialize pdmqryQueryPlayEvent
romfsExit romfsInit setExit setGetSystemLanguage setInitialize svcSleepThread timeGetCurrentTime timeToCalendarTimeWithMyRule""".split())
SERVICOS = r"account|applet|framebuffer|nacp|ns|nwindow|pad|pdm\w*?|romfs|svc|time|fs|fsdev|fsp|ncm|pm|pmdmnt|pmshell|set|setsys|spl|smInit|sm|bpc|nv|nifm|socket|usb|lr|es|caps\w*?|hid\w*?|service|ro|ldr|psm|i2c|gpio|clkrst|pcv|apm"
erros = []
def erro(a, l, m): erros.append(f"{a}:{l}: {m}")
for a in sorted(os.listdir(F)):
    if not a.endswith((".cpp", ".hpp")) or a == "fonte_dados.cpp": continue
    t = re.sub(r"//[^\n]*", "", open(os.path.join(F, a), encoding="utf-8").read())
    for m in re.finditer(rf"\b((?:{SERVICOS})[A-Z]\w*)\s*\(", t):
        if m[1] not in PERMITIDAS: erro(a, t[:m.start()].count("\n") + 1, f"chamada nao permitida: {m[1]}")
    for m in re.finditer(r"\b(fopen|abrir|fwrite|fprintf|fputs|fputc|remove|rename|mkdir|rmdir|unlink|ftruncate|open|write|system|exec\w*|ofstream|fstream|freopen)\s*\(([^;]*)", t):
        n = t[:m.start()].count("\n") + 1; antes = t[:m.start()]; dentro = a == "arquivos.cpp" and antes.rfind("bool Arquivos::gravar(") > antes.rfind("\n}\n")
        leitura = m[1] == "abrir" and re.search(r',\s*"rb"\s*\)', m[2]) or m[1] == "abrir" and "const char *modo" in m[2] or m[1] == "fopen" and "modo" in m[2]
        if not (dentro or leitura or (m[1] == "mkdir" and m[2].startswith("RAIZ,"))): erro(a, n, f"gravacao fora do lugar permitido: {m[0][:60]}")
    for m in re.finditer(r'"([a-z]+):/([^"]*)"', t):
        if m[0] not in ('"sdmc:/config"', '"romfs:/titulos.txt"'): erro(a, t[:m.start()].count("\n") + 1, f"caminho nao permitido: {m[0]}")
    if re.search(r"\b(asm|__asm__|armDCache|virtmem|envSet|reinterpret_cast<void\s*\(\*)", t): erro(a, 0, "acesso de baixo nivel")
if erros: print("\n".join(erros)); sys.exit(1)
print("seguranca ok: so consulta o console e so grava na propria pasta")
