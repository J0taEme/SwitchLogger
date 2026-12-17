#include "icones.hpp"

#include <cstring>
#include <vector>

const Imagem &icone(const char *nome) {
    static std::vector<Imagem> prontos;
    static const Imagem vazio;
    if (prontos.empty()) {
        for (int i = 0; i < N_ICONES; i++) {
            Imagem m;
            m.larg = m.alt = TAM_ICONE;
            m.px.assign(ICONES[i].px, ICONES[i].px + TAM_ICONE * TAM_ICONE);
            prontos.push_back(std::move(m));
        }
    }
    for (int i = 0; i < N_ICONES; i++)
        if (std::strcmp(ICONES[i].nome, nome) == 0) return prontos[(size_t)i];
    return vazio;
}
