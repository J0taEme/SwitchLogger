#include "arquivos.hpp"

#include <sys/stat.h>

#include <algorithm>
#include <cerrno>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace {
struct Fechar {
    void operator()(FILE *f) const { std::fclose(f); }
};
using Arquivo = std::unique_ptr<FILE, Fechar>;

Arquivo abrir(const std::string &c, const char *modo) { return Arquivo(std::fopen(c.c_str(), modo)); }

Jogo *achar(std::vector<Jogo> &jogos, uint64_t id) {
    auto it = std::lower_bound(jogos.begin(), jogos.end(), id,
                               [](const Jogo &j, uint64_t v) { return j.id < v; });
    return it != jogos.end() && it->id == id ? &*it : nullptr;
}

bool lerLinha(FILE *a, std::string &l) {
    char b[1024];
    while (std::fgets(b, sizeof b, a)) {
        size_t n = std::strlen(b);
        if (n + 1 == sizeof b && b[n - 1] != '\n') {
            int c;
            while ((c = std::fgetc(a)) != EOF && c != '\n') {}
            continue;
        }
        while (n && (b[n - 1] == '\n' || b[n - 1] == '\r')) n--;
        l.assign(b, n);
        return true;
    }
    return false;
}

bool lerId(const std::string &l, uint64_t &id) {
    if (l.size() < 18 || l[16] != ' ') return false;
    id = 0;
    for (size_t i = 0; i < 16; i++) {
        char c = l[i];
        int v = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (v < 0) return false;
        id = id << 4 | (uint64_t)v;
    }
    return true;
}

std::string linhaId(uint64_t id) {
    char b[24];
    std::snprintf(b, sizeof b, "%016" PRIX64 " ", id);
    return b;
}
}

bool Arquivos::gravar(const char *nome, const std::string &conteudo) {
    mkdir(pasta_.c_str(), 0777);
    if (const char *barra = std::strrchr(nome, '/')) mkdir((pasta_ + "/" + std::string(nome, barra)).c_str(), 0777);
    std::string fim = pasta_ + "/" + nome, novo = fim + ".novo";
    Arquivo a = abrir(novo, "wb");
    if (!a) return false;
    bool ok = std::fwrite(conteudo.data(), 1, conteudo.size(), a.get()) == conteudo.size();
    ok = std::fclose(a.release()) == 0 && ok;
    if (!ok) {
        std::remove(novo.c_str());
        return false;
    }
    std::remove(fim.c_str());
    return std::rename(novo.c_str(), fim.c_str()) == 0;
}

void Arquivos::lerMarcas(std::vector<Jogo> &jogos) {
    outrasMarcas_.clear();
    std::string c = pasta_ + "/marcas.txt";
    errno = 0;
    Arquivo a = abrir(c, "rb");
    marcasIlegiveis_ = !a && errno != ENOENT;
    if (!a) a = abrir(c + ".novo", "rb");
    if (!a) return;
    std::string l;
    while (lerLinha(a.get(), l)) {
        uint64_t id, corte = 0;
        int de, ate, n = 0;
        if (!lerId(l, id) || std::sscanf(l.c_str() + 17, "%d %d %" SCNu64 " %d", &de, &ate, &corte, &n) < 3)
            continue;
        Jogo *j = achar(jogos, id);
        if (!j) {
            outrasMarcas_.push_back(l);
            continue;
        }
        auto valido = [](int d) { return d == SEM_DIA || (d > -100000 && d < 100000); };
        if (valido(de) && valido(ate) && (de == SEM_DIA || ate == SEM_DIA || de <= ate)) {
            j->marcaInicio = de;
            j->marcaFim = ate;
        }
        j->aplicarCorte(corte, n);
    }
    if (std::ferror(a.get())) marcasIlegiveis_ = true;
}

bool Arquivos::salvarMarcas(const std::vector<Jogo> &jogos) {
    if (marcasIlegiveis_) return false;
    std::string t;
    for (const Jogo &j : jogos) {
        if (!j.temMarca() && !j.apagadas) continue;
        char b[80];
        std::snprintf(b, sizeof b, "%d %d %" PRIu64 " %d\n", j.marcaInicio, j.marcaFim, j.corte(), j.apagadas);
        t += linhaId(j.id) + b;
    }
    for (const std::string &l : outrasMarcas_) t += l + "\n";
    return gravar("marcas.txt", t);
}

bool Arquivos::lerIdioma(Idioma &idioma) {
    Arquivo a = abrir(pasta_ + "/idioma.txt", "rb");
    if (!a) a = abrir(pasta_ + "/idioma.txt.novo", "rb");
    std::string l;
    if (!a || !lerLinha(a.get(), l)) return false;
    if (l == "pt") idioma = Idioma::PT;
    else if (l == "en") idioma = Idioma::EN;
    else return false;
    return true;
}

bool Arquivos::salvarIdioma(Idioma idioma) { return gravar("idioma.txt", idioma == Idioma::PT ? "pt\n" : "en\n"); }

void Arquivos::lerNomes(std::vector<Jogo> &jogos) {
    outrosNomes_.clear();
    Arquivo a = abrir(pasta_ + "/nomes.txt", "rb");
    if (!a) a = abrir(pasta_ + "/nomes.txt.novo", "rb");
    if (!a) return;
    std::string l;
    while (lerLinha(a.get(), l)) {
        uint64_t id;
        if (!lerId(l, id)) continue;
        if (Jogo *j = achar(jogos, id))
            j->nome = limparNome(l.c_str() + 17, l.size() - 17);
        else
            outrosNomes_.push_back(l);
    }
}

bool Arquivos::salvarNomes(const std::vector<Jogo> &jogos) {
    std::string t;
    for (const Jogo &j : jogos)
        if (!j.nome.empty()) t += linhaId(j.id) + j.nome + "\n";
    for (const std::string &l : outrosNomes_) t += l + "\n";
    return gravar("nomes.txt", t);
}

void Arquivos::lerTitulos(const char *caminho, std::vector<Jogo> &jogos) {
    Arquivo a = abrir(caminho, "rb");
    if (!a) return;
    std::string l;
    while (lerLinha(a.get(), l)) {
        uint64_t id;
        if (!lerId(l, id)) continue;
        Jogo *j = achar(jogos, id);
        if (j && j->nome.empty()) j->nome = limparNome(l.c_str() + 17, l.size() - 17);
    }
}

std::vector<uint8_t> Arquivos::lerCapaGuardada(uint64_t id, size_t max) {
    char nome[48];
    std::snprintf(nome, sizeof nome, "/capas/%016" PRIX64 ".jpg", id);
    Arquivo a = abrir(pasta_ + nome, "rb");
    std::vector<uint8_t> v;
    if (!a) return v;
    v.resize(max + 1);
    v.resize(std::fread(v.data(), 1, v.size(), a.get()));
    if (v.size() > max) v.clear();
    return v;
}

bool Arquivos::guardarCapa(uint64_t id, const uint8_t *dados, size_t tam) {
    if (!dados || !tam) return false;
    std::vector<uint8_t> atual = lerCapaGuardada(id, tam);
    if (atual.size() == tam && std::memcmp(atual.data(), dados, tam) == 0) return true;
    char nome[48];
    std::snprintf(nome, sizeof nome, "capas/%016" PRIX64 ".jpg", id);
    return gravar(nome, std::string(reinterpret_cast<const char *>(dados), tam));
}
