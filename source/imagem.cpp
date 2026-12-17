#include "imagem.hpp"

#include <algorithm>
#include <cmath>

namespace {
constexpr int LADO_MAX = 1024;
const uint8_t ZIGUE[64] = {0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48,
                           41, 34, 27, 20, 13, 6,  7,  14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23,
                           30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

struct Huffman {
    bool ok = false;
    int32_t maior[17] = {};
    int32_t desloc[17] = {};
    uint8_t valores[256] = {};
};

struct Componente {
    int id = 0, h = 0, v = 0, tq = 0, td = 0, ta = 0, dc = 0, passo = 0, linhas = 0;
    std::vector<uint8_t> px;
};

uint8_t limitar(float f) { return (uint8_t)(f <= 0 ? 0 : f >= 255 ? 255 : (int)(f + 0.5f)); }

class Jpeg {
public:
    Jpeg(const uint8_t *d, size_t n) : d_(d), n_(n) {}
    bool ler();
    Imagem montar() const;

private:
    bool tabelaQ(size_t p, size_t fim);
    bool tabelaH(size_t p, size_t fim);
    bool quadro(size_t p, size_t fim);
    bool varredura(size_t p, size_t fim);
    bool dados();
    bool bloco(Componente &c, int bx, int by);
    int bit();
    int simbolo(const Huffman &h);
    int valor(int bits);

    const uint8_t *d_;
    size_t n_, pos_ = 0;
    uint32_t acum_ = 0;
    int nbits_ = 0, faltou_ = 0;
    int larg_ = 0, alt_ = 0, nc_ = 0, hmax_ = 1, vmax_ = 1, intervalo_ = 0;
    uint16_t q_[4][64] = {};
    bool temQ_[4] = {};
    Huffman dc_[4], ac_[4];
    Componente c_[3];
};

int Jpeg::bit() {
    if (!nbits_) {
        uint8_t b = 0;
        if (pos_ < n_ && !(d_[pos_] == 0xFF && (pos_ + 1 >= n_ || d_[pos_ + 1] != 0))) {
            b = d_[pos_];
            pos_ += b == 0xFF ? 2 : 1;
        } else {
            faltou_++;
        }
        acum_ = b;
        nbits_ = 8;
    }
    nbits_--;
    return (int)(acum_ >> nbits_ & 1);
}

int Jpeg::simbolo(const Huffman &h) {
    int32_t c = 0;
    for (int t = 1; t <= 16; t++) {
        c = c << 1 | bit();
        if (h.maior[t] >= 0 && c <= h.maior[t]) {
            int32_t i = c + h.desloc[t];
            return i >= 0 && i < 256 ? h.valores[i] : -1;
        }
    }
    return -1;
}

int Jpeg::valor(int bits) {
    if (!bits) return 0;
    int v = 0;
    for (int i = 0; i < bits; i++) v = v << 1 | bit();
    return v < 1 << (bits - 1) ? v - (1 << bits) + 1 : v;
}

bool Jpeg::tabelaQ(size_t p, size_t fim) {
    while (p < fim) {
        int t = d_[p] & 15, grande = d_[p] >> 4;
        p++;
        if (t > 3 || grande > 1 || fim - p < (grande ? 128u : 64u)) return false;
        for (int i = 0; i < 64; i++) {
            q_[t][ZIGUE[i]] = (uint16_t)(grande ? d_[p] << 8 | d_[p + 1] : d_[p]);
            p += grande ? 2 : 1;
        }
        temQ_[t] = true;
    }
    return true;
}

bool Jpeg::tabelaH(size_t p, size_t fim) {
    while (p < fim) {
        if (fim - p < 17) return false;
        int classe = d_[p] >> 4, t = d_[p] & 15;
        if (classe > 1 || t > 3) return false;
        const uint8_t *cont = d_ + p + 1;
        p += 17;
        Huffman h;
        int32_t codigo = 0, k = 0;
        for (int i = 1; i <= 16; i++) {
            h.desloc[i] = k - codigo;
            codigo += cont[i - 1];
            k += cont[i - 1];
            if (k > 256 || codigo > 1 << i) return false;
            h.maior[i] = cont[i - 1] ? codigo - 1 : -1;
            codigo <<= 1;
        }
        if (fim - p < (size_t)k) return false;
        std::copy(d_ + p, d_ + p + k, h.valores);
        p += (size_t)k;
        h.ok = true;
        (classe ? ac_ : dc_)[t] = h;
    }
    return true;
}

bool Jpeg::quadro(size_t p, size_t fim) {
    if (nc_ || fim - p < 6 || d_[p] != 8) return false;
    alt_ = d_[p + 1] << 8 | d_[p + 2];
    larg_ = d_[p + 3] << 8 | d_[p + 4];
    int nc = d_[p + 5];
    if (larg_ < 1 || alt_ < 1 || larg_ > LADO_MAX || alt_ > LADO_MAX || (nc != 1 && nc != 3) ||
        fim - p < 6 + 3 * (size_t)nc)
        return false;
    for (int i = 0; i < nc; i++) {
        Componente &c = c_[i];
        const uint8_t *e = d_ + p + 6 + 3 * i;
        c.id = e[0];
        c.h = e[1] >> 4;
        c.v = e[1] & 15;
        c.tq = e[2];
        if (c.h < 1 || c.h > 2 || c.v < 1 || c.v > 2 || c.tq > 3) return false;
        if (nc == 1) c.h = c.v = 1;
        hmax_ = std::max(hmax_, c.h);
        vmax_ = std::max(vmax_, c.v);
    }
    nc_ = nc;
    int mx = (larg_ + 8 * hmax_ - 1) / (8 * hmax_), my = (alt_ + 8 * vmax_ - 1) / (8 * vmax_);
    for (int i = 0; i < nc; i++) {
        c_[i].passo = mx * c_[i].h * 8;
        c_[i].linhas = my * c_[i].v * 8;
        c_[i].px.assign((size_t)c_[i].passo * (size_t)c_[i].linhas, 128);
    }
    return true;
}

bool Jpeg::bloco(Componente &c, int bx, int by) {
    const Huffman &hd = dc_[c.td], &ha = ac_[c.ta];
    const uint16_t *q = q_[c.tq];
    float f[64] = {};
    int t = simbolo(hd);
    if (t < 0 || t > 11) return false;
    c.dc += valor(t);
    if (c.dc < -32768 || c.dc > 32767) return false;
    f[0] = (float)(c.dc * q[0]);
    for (int k = 1; k < 64; k++) {
        int rs = simbolo(ha);
        if (rs < 0) return false;
        int r = rs >> 4, s = rs & 15;
        if (!s) {
            if (r != 15) break;
            k += 15;
            continue;
        }
        k += r;
        if (k > 63 || s > 10) return false;
        f[ZIGUE[k]] = (float)(valor(s) * q[ZIGUE[k]]);
    }
    static const struct Cossenos {
        float v[8][8];
        Cossenos() : v() {
            for (int x = 0; x < 8; x++)
                for (int u = 0; u < 8; u++)
                    v[x][u] = (u ? 0.5f : 0.35355339f) * std::cos((float)((2 * x + 1) * u) * 0.19634954f);
        }
    } cos;
    float m[64];
    for (int u = 0; u < 8; u++)
        for (int y = 0; y < 8; y++) {
            float s = 0;
            for (int v = 0; v < 8; v++) s += cos.v[y][v] * f[v * 8 + u];
            m[y * 8 + u] = s;
        }
    uint8_t *o = c.px.data() + (size_t)(by * 8) * (size_t)c.passo + bx * 8;
    for (int y = 0; y < 8; y++, o += c.passo)
        for (int x = 0; x < 8; x++) {
            float s = 128;
            for (int u = 0; u < 8; u++) s += cos.v[x][u] * m[y * 8 + u];
            o[x] = limitar(s);
        }
    return true;
}

bool Jpeg::dados() {
    int mx = c_[0].passo / (8 * c_[0].h), my = c_[0].linhas / (8 * c_[0].v);
    int restantes = intervalo_;
    for (int y = 0; y < my; y++)
        for (int x = 0; x < mx; x++) {
            if (intervalo_ && !restantes) {
                nbits_ = 0;
                while (pos_ + 1 < n_ && !(d_[pos_] == 0xFF && d_[pos_ + 1] >= 0xD0 && d_[pos_ + 1] <= 0xD7)) pos_++;
                if (pos_ + 1 >= n_) return false;
                pos_ += 2;
                restantes = intervalo_;
                for (Componente &c : c_) c.dc = 0;
            }
            restantes--;
            for (int i = 0; i < nc_; i++)
                for (int v = 0; v < c_[i].v; v++)
                    for (int h = 0; h < c_[i].h; h++)
                        if (!bloco(c_[i], x * c_[i].h + h, y * c_[i].v + v)) return false;
            if (faltou_ > 64) return false;
        }
    return true;
}

bool Jpeg::varredura(size_t p, size_t fim) {
    if (!nc_ || fim - p < 1 || d_[p] != nc_ || fim - p < 4 + 2 * (size_t)nc_) return false;
    for (int i = 0; i < nc_; i++) {
        Componente &c = c_[i];
        const uint8_t *e = d_ + p + 1 + 2 * i;
        c.td = e[1] >> 4;
        c.ta = e[1] & 15;
        if (e[0] != c.id || c.td > 3 || c.ta > 3 || !dc_[c.td].ok || !ac_[c.ta].ok || !temQ_[c.tq]) return false;
    }
    pos_ = fim;
    return dados();
}

bool Jpeg::ler() {
    if (n_ < 4 || d_[0] != 0xFF || d_[1] != 0xD8) return false;
    size_t p = 2;
    while (n_ - p >= 4) {
        if (d_[p] != 0xFF) return false;
        uint8_t m = d_[p + 1];
        if (m == 0xFF) {
            p++;
            continue;
        }
        size_t tam = (size_t)(d_[p + 2] << 8 | d_[p + 3]), ini = p + 4, fim = p + 2 + tam;
        if (tam < 2 || fim > n_) return false;
        switch (m) {
            case 0xDB: if (!tabelaQ(ini, fim)) return false; break;
            case 0xC4: if (!tabelaH(ini, fim)) return false; break;
            case 0xC0: case 0xC1: if (!quadro(ini, fim)) return false; break;
            case 0xDD: if (fim - ini < 2) return false; intervalo_ = d_[ini] << 8 | d_[ini + 1]; break;
            case 0xDA: return varredura(ini, fim);
            default:
                if (m < 0xE0 && m != 0xC8) return false;
        }
        p = fim;
    }
    return false;
}

Imagem Jpeg::montar() const {
    Imagem r;
    r.larg = larg_;
    r.alt = alt_;
    r.px.resize((size_t)larg_ * (size_t)alt_);
    auto em = [this](int i, int x, int y) {
        const Componente &c = c_[i];
        if (c.h == hmax_ && c.v == vmax_) return (float)c.px[(size_t)y * (size_t)c.passo + (size_t)x];
        auto eixo = [](int p, int n, int max, int total, int &a, int &b) {
            float f = std::max(0.0f, ((float)p + 0.5f) * (float)n / (float)max - 0.5f);
            int fim = (total * n + max - 1) / max - 1;
            a = std::min((int)f, fim);
            b = std::min(a + 1, fim);
            return f - (float)(int)f;
        };
        int x0, x1, y0, y1;
        float fx = eixo(x, c.h, hmax_, larg_, x0, x1), fy = eixo(y, c.v, vmax_, alt_, y0, y1);
        const uint8_t *l0 = &c.px[(size_t)y0 * (size_t)c.passo], *l1 = &c.px[(size_t)y1 * (size_t)c.passo];
        float t = (float)l0[x0] + fx * (float)(l0[x1] - l0[x0]), u = (float)l1[x0] + fx * (float)(l1[x1] - l1[x0]);
        return t + fy * (u - t);
    };
    for (int y = 0, k = 0; y < alt_; y++)
        for (int x = 0; x < larg_; x++, k++) {
            float l = em(0, x, y), cb = nc_ == 3 ? em(1, x, y) - 128 : 0, cr = nc_ == 3 ? em(2, x, y) - 128 : 0;
            r.px[(size_t)k] = limitar(l + 1.402f * cr) | (uint32_t)limitar(l - 0.344136f * cb - 0.714136f * cr) << 8 |
                              (uint32_t)limitar(l + 1.772f * cb) << 16 | 0xFF000000u;
        }
    return r;
}
}

Imagem lerJpeg(const uint8_t *d, size_t n) {
    Jpeg j(d, n);
    return d && j.ler() ? j.montar() : Imagem();
}

Imagem reduzir(const Imagem &o, int larg, int alt) {
    Imagem r;
    if (o.vazia() || larg < 1 || alt < 1) return r;
    r.larg = std::min(larg, o.larg);
    r.alt = std::min(alt, o.alt);
    r.px.resize((size_t)r.larg * (size_t)r.alt);
    const float ex = (float)o.larg / (float)r.larg, ey = (float)o.alt / (float)r.alt;
    for (int y = 0; y < r.alt; y++)
        for (int x = 0; x < r.larg; x++) {
            float x0 = (float)x * ex, x1 = x0 + ex, y0 = (float)y * ey, y1 = y0 + ey, s[3] = {}, p = 0;
            for (int sy = (int)y0; sy < o.alt && (float)sy < y1; sy++)
                for (int sx = (int)x0; sx < o.larg && (float)sx < x1; sx++) {
                    float w = (std::min(x1, (float)(sx + 1)) - std::max(x0, (float)sx)) *
                              (std::min(y1, (float)(sy + 1)) - std::max(y0, (float)sy));
                    uint32_t c = o.px[(size_t)sy * (size_t)o.larg + (size_t)sx];
                    for (int i = 0; i < 3; i++) s[i] += w * (float)(c >> (8 * i) & 255);
                    p += w;
                }
            uint32_t c = 0xFF000000u;
            for (int i = 0; i < 3; i++) c |= (uint32_t)limitar(p > 0 ? s[i] / p : 0) << (8 * i);
            r.px[(size_t)y * (size_t)r.larg + (size_t)x] = c;
        }
    return r;
}
