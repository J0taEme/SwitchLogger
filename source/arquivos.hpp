#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "idioma.hpp"
#include "registro.hpp"

class Arquivos {
public:
    explicit Arquivos(std::string pasta) : pasta_(std::move(pasta)) {}

    void lerMarcas(std::vector<Jogo> &jogos);
    bool salvarMarcas(const std::vector<Jogo> &jogos);

    void lerNomes(std::vector<Jogo> &jogos);
    bool salvarNomes(const std::vector<Jogo> &jogos);
    static void lerTitulos(const char *caminho, std::vector<Jogo> &jogos);

    bool lerIdioma(Idioma &idioma);
    bool salvarIdioma(Idioma idioma);

    std::vector<uint8_t> lerCapaGuardada(uint64_t id, size_t max);
    bool guardarCapa(uint64_t id, const uint8_t *dados, size_t tam);

private:
    bool gravar(const char *nome, const std::string &conteudo);
    std::string pasta_;
    std::vector<std::string> outrasMarcas_, outrosNomes_;
    bool marcasIlegiveis_ = false;
};
