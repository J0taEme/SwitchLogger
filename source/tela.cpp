#include "tela.hpp"

#include <algorithm>
#include <cmath>

namespace {
const Glifo *achar(const Fonte &f, uint32_t c) {
    const Glifo *fim = f.glifos + f.total;
    const Glifo *g = std::lower_bound(f.glifos, fim, c,
                                      [](const Glifo &a, uint32_t v) { return a.codigo < v; });
    return g != fim && g->codigo == c ? g : nullptr;
}

const Glifo &glifo(const Fonte &f, uint32_t c) {
    const Glifo *g = achar(f, c);
    if (!g) g = achar(f, '?');
    return g ? *g : f.glifos[0];
}

inline uint32_t misturar(uint32_t fundo, uint32_t cor, uint32_t a) {
    uint32_t r = ((fundo & 0xFF) * (15 - a) + (cor & 0xFF) * a) / 15;
    uint32_t g = ((fundo >> 8 & 0xFF) * (15 - a) + (cor >> 8 & 0xFF) * a) / 15;
    uint32_t b = ((fundo >> 16 & 0xFF) * (15 - a) + (cor >> 16 & 0xFF) * a) / 15;
    return r | g << 8 | b << 16 | 0xFF000000u;
}
}

uint32_t lerUtf8(const char *&p) {
    const auto *s = reinterpret_cast<const unsigned char *>(p);
    uint32_t c = *s;
    int n = c < 0x80 ? 0 : c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : -1;
    p++;
    if (n == 0) return c;
    if (n < 0) return 0xFFFD;
    c &= 0x3Fu >> n;
    for (int i = 1; i <= n; i++) {
        if ((s[i] & 0xC0) != 0x80) return 0xFFFD;
        c = c << 6 | (s[i] & 0x3F);
    }
    p += n;
    return c;
}

bool temGlifo(uint32_t c) { return achar(fonteTexto, c) != nullptr; }

int larguraTexto(const Fonte &f, const char *t) {
    int l = 0;
    while (*t) l += glifo(f, lerUtf8(t)).avanco;
    return l;
}

void Tela::retangulo(int x, int y, int l, int a, Cor c) {
    if (!mem) return;
    int x1 = std::min(x + l, L), y1 = std::min(y + a, A);
    x = std::max(x, 0);
    for (y = std::max(y, 0); y < y1 && x < x1; y++) {
        auto *p = reinterpret_cast<uint32_t *>(mem + (size_t)y * passo);
        std::fill(p + x, p + x1, c);
    }
}

void Tela::cartao(int x, int y, int l, int a, int raio, Cor c, bool embaixo) {
    raio = std::max(0, std::min(raio, std::min(l, a) / 2));
    if (!mem || l <= 0 || a <= 0 || x < 0 || y < 0 || x + l > L || y + a > A) return;
    for (int i = 0; i < a; i++) {
        const bool curva = i < raio || (embaixo && i >= a - raio);
        if (!curva) {
            retangulo(x, y + i, l, 1, c);
            continue;
        }
        retangulo(x + raio, y + i, l - 2 * raio, 1, c);
        const float dy = (float)raio - (float)std::min(i, a - 1 - i) - 0.5f;
        auto *linha = reinterpret_cast<uint32_t *>(mem + (size_t)(y + i) * passo);
        for (int k = 0; k < raio; k++) {
            const float dx = (float)raio - (float)k - 0.5f;
            const float cobre = (float)raio - std::sqrt(dx * dx + dy * dy) + 0.5f;
            const auto al = (uint32_t)(std::max(0.0f, std::min(1.0f, cobre)) * 15.0f + 0.5f);
            linha[x + k] = misturar(linha[x + k], c, al);
            linha[x + l - 1 - k] = misturar(linha[x + l - 1 - k], c, al);
        }
    }
}

int Tela::texto(int x, int y, const Fonte &f, Cor cor, const char *t, int max) {
    if (!mem) return x;
    const int fim = x + max;
    const int pontos = glifo(f, 0x2026).avanco;
    const bool cortar = larguraTexto(f, t) > max;
    while (*t) {
        uint32_t c = lerUtf8(t);
        const Glifo *g = &glifo(f, c);
        bool ultimo = false;
        if (cortar && x + g->avanco + pontos > fim) {
            g = &glifo(f, 0x2026);
            ultimo = true;
        }
        const uint8_t *b = f.bits + g->pos;
        for (int gy = 0, i = 0; gy < g->alt; gy++) {
            int py = y + g->dy + gy;
            if (py < 0 || py >= A) {
                i += g->larg;
                continue;
            }
            auto *linha = reinterpret_cast<uint32_t *>(mem + (size_t)py * passo);
            for (int gx = 0; gx < g->larg; gx++, i++) {
                uint32_t a = i & 1 ? b[i >> 1] & 15u : b[i >> 1] >> 4;
                int px = x + g->dx + gx;
                if (a && px >= 0 && px < L) linha[px] = a == 15 ? cor : misturar(linha[px], cor, a);
            }
        }
        x += g->avanco;
        if (ultimo) break;
    }
    return x;
}

void Tela::imagem(int x, int y, const Imagem &i) {
    if (!mem || i.vazia() || x < 0 || y < 0 || x + i.larg > L || y + i.alt > A) return;
    for (int l = 0; l < i.alt; l++) {
        const uint32_t *o = i.px.data() + (size_t)l * (size_t)i.larg;
        std::copy(o, o + i.larg, reinterpret_cast<uint32_t *>(mem + (size_t)(y + l) * passo) + x);
    }
}

void Tela::imagemComAlfa(int x, int y, const Imagem &i) {
    if (!mem || i.vazia() || x < 0 || y < 0 || x + i.larg > L || y + i.alt > A) return;
    for (int l = 0; l < i.alt; l++) {
        const uint32_t *o = i.px.data() + (size_t)l * (size_t)i.larg;
        uint8_t *d = mem + (size_t)(y + l) * passo + (size_t)x * 4;
        for (int c = 0; c < i.larg; c++, d += 4) {
            const uint32_t p = o[c], a = p >> 24;
            for (int k = 0; k < 3; k++) d[k] = (uint8_t)((((p >> (8 * k)) & 255) * a + d[k] * (255 - a) + 127) / 255);
        }
    }
}

void Tela::direita(int x, int y, const Fonte &f, Cor c, const std::string &t) {
    texto(x - larguraTexto(f, t.c_str()), y, f, c, t);
}
