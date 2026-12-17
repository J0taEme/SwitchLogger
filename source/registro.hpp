#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

constexpr int SEM_DIA = INT32_MIN;
constexpr size_t TAM_EVENTO = 0x38;
constexpr int MAX_USUARIOS = 31;

constexpr int TODOS = -1, SEM_USUARIO = -2;

struct Sessao {
    uint64_t inicioUtc = 0;
    int64_t inicio = 0, fim = 0;
    uint32_t segundos = 0;
    uint32_t usuarios = 0;
};

struct Fatia {
    int32_t dia;
    uint32_t sessao;
    uint32_t segundos;
};

struct Dia {
    int32_t dia;
    uint32_t sessoes;
    int64_t segundos;
};

struct Resumo {
    int64_t segundos = 0;
    int dias = 0, sessoes = 0;
    int64_t primeira = 0, ultima = 0;
};

struct Jogo {
    uint64_t id = 0;
    std::string nome;
    std::vector<Sessao> sessoes;
    std::vector<Fatia> fatias;
    bool aberto = false;
    bool instalado = true;
    int apagadas = 0;
    int marcaInicio = SEM_DIA, marcaFim = SEM_DIA;

    std::vector<Dia> dias;
    Resumo total, prazo;

    void atualizar(int usuario);
    Resumo resumo(int de, int ate, int usuario) const;
    std::vector<Fatia> fatiasDoDia(int dia, int usuario) const;
    bool visivel(uint32_t sessao, int usuario) const;
    bool temMarca() const { return marcaInicio != SEM_DIA || marcaFim != SEM_DIA; }
    bool tudoApagado() const { return apagadas >= (int)sessoes.size(); }

    void apagar(int quantas);
    int sessoesAntesDe(int dia) const;
    uint64_t corte() const;
    void aplicarCorte(uint64_t utc, int quantas);
};

struct Data {
    int ano, mes, dia;
};

int diaDe(int64_t segundosLocais);
Data dataDe(int dia);
int diaDaData(int ano, int mes, int dia);
std::string textoDia(int dia);
std::string textoDiaHora(int64_t segundosLocais);
std::string textoDuracao(int64_t segundos);
const char *diaDaSemana(int dia);

std::string limparNome(const char *utf8, size_t max);

class Leitor {
public:
    using Uid = std::array<uint8_t, 16>;
    using Fuso = int64_t (*)(uint64_t utc);

    explicit Leitor(Fuso fuso) : fuso_(fuso) {}
    void evento(const uint8_t *bruto);
    std::vector<Jogo> terminar();
    std::vector<Uid> usuarios;

private:
    struct Aberto {
        Jogo jogo;
        int sessao = -1;
        bool foco = false;
        uint64_t focoHora = 0, focoContinuo = 0;
    };
    void conta(const uint8_t *e);
    static void somar(Jogo &j, uint32_t sessao, int64_t inicio, int64_t segundos);
    Fuso fuso_;
    std::map<uint64_t, Aberto> abertos_;
    uint64_t atual_ = 0;
};
