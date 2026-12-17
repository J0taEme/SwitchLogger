#pragma once
#include <cstdint>
#include <string>

#include "imagem.hpp"

struct Glifo {
    uint16_t codigo;
    uint32_t pos;
    uint8_t larg, alt;
    int8_t dx, dy;
    uint8_t avanco;
};

struct Fonte {
    const Glifo *glifos;
    int total;
    const uint8_t *bits;
    int subida;
};
extern const Fonte fonteTexto, fonteTitulo;

using Cor = uint32_t;
constexpr Cor rgb(unsigned r, unsigned g, unsigned b) { return r | g << 8 | b << 16 | 0xFF000000u; }

struct Tela {
    static constexpr int L = 1280, A = 720;
    uint8_t *mem;
    uint32_t passo;

    void retangulo(int x, int y, int l, int a, Cor c);
    void cartao(int x, int y, int l, int a, int raio, Cor c, bool embaixo = true);
    int texto(int x, int y, const Fonte &f, Cor c, const char *t, int max = L);
    int texto(int x, int y, const Fonte &f, Cor c, const std::string &t, int max = L) {
        return texto(x, y, f, c, t.c_str(), max);
    }
    void imagem(int x, int y, const Imagem &i);
    void imagemComAlfa(int x, int y, const Imagem &i);
    void direita(int x, int y, const Fonte &f, Cor c, const std::string &t);
};

int larguraTexto(const Fonte &f, const char *t);
uint32_t lerUtf8(const char *&p);
bool temGlifo(uint32_t codigo);
