#pragma once
#include <cstdint>

#include "imagem.hpp"

constexpr int TAM_ICONE = 34;

struct IconeDado {
    const char *nome;
    const uint32_t *px;
};
extern const IconeDado ICONES[];
extern const int N_ICONES;

const Imagem &icone(const char *nome);
