#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

struct Imagem {
    int larg = 0, alt = 0;
    std::vector<uint32_t> px;
    bool vazia() const { return px.empty(); }
};

Imagem lerJpeg(const uint8_t *dados, size_t tam);
Imagem reduzir(const Imagem &o, int larg, int alt);
