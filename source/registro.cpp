#include "registro.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "idioma.hpp"
#include "tela.hpp"

namespace {
constexpr int64_t SEG_DIA = 86400;
constexpr uint64_t HORA_MAX = 7258118400;
constexpr uint64_t FOCO_MAX = 366 * 86400;

template <typename T>
T ler(const uint8_t *p) {
    T v;
    std::memcpy(&v, p, sizeof v);
    return v;
}

uint64_t tituloEm(const uint8_t *p) {
    return ((uint64_t)ler<uint32_t>(p) << 32 | ler<uint32_t>(p + 4)) & ~0xFFFULL;
}
}

int diaDe(int64_t s) { return (int)(s >= 0 ? s / SEG_DIA : -((-s + SEG_DIA - 1) / SEG_DIA)); }

Data dataDe(int dia) {
    int64_t z = (int64_t)dia + 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    int64_t doe = z - era * 146097;
    int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int64_t mp = (5 * doy + 2) / 153;
    int d = (int)(doy - (153 * mp + 2) / 5 + 1);
    int m = (int)(mp < 10 ? mp + 3 : mp - 9);
    return {(int)(yoe + era * 400 + (m <= 2)), m, d};
}

int diaDaData(int a, int m, int d) {
    a -= m <= 2;
    int era = (a >= 0 ? a : a - 399) / 400;
    int yoe = a - era * 400;
    int doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

std::string textoDia(int dia) {
    Data d = dataDe(dia);
    char b[40];
    if (idiomaAtual == Idioma::PT)
        std::snprintf(b, sizeof b, "%02d/%02d/%04d", d.dia, d.mes, d.ano);
    else
        std::snprintf(b, sizeof b, "%04d-%02d-%02d", d.ano, d.mes, d.dia);
    return b;
}

std::string textoDiaHora(int64_t s) {
    int dia = diaDe(s);
    int r = (int)(s - (int64_t)dia * SEG_DIA);
    char b[24];
    std::snprintf(b, sizeof b, " %02d:%02d", r / 3600, r % 3600 / 60);
    return textoDia(dia) + b;
}

std::string textoDuracao(int64_t s) {
    char b[32];
    std::snprintf(b, sizeof b, "%lldh%02dm", (long long)(s / 3600), (int)(s % 3600 / 60));
    return b;
}

const char *diaDaSemana(int dia) {
    static const char *pt[] = {"dom", "seg", "ter", "qua", "qui", "sex", "sáb"};
    static const char *en[] = {"sun", "mon", "tue", "wed", "thu", "fri", "sat"};
    return (idiomaAtual == Idioma::PT ? pt : en)[((dia % 7) + 7 + 4) % 7];
}

std::string limparNome(const char *t, size_t max) {
    std::string bruto(t, strnlen(t, max)), r;
    const char *p = bruto.c_str();
    while (*p) {
        const char *antes = p;
        uint32_t c = lerUtf8(p);
        if (c <= ' ' || c == 0xA0 || c == 0x3000) {
            if (!r.empty() && r.back() != ' ') r += ' ';
        } else if (c == 0x200B || c == 0xFEFF || c == 0xAD) {
            continue;
        } else if (!temGlifo(c)) {
            return "";
        } else {
            r.append(antes, (size_t)(p - antes));
        }
    }
    if (!r.empty() && r.back() == ' ') r.pop_back();
    return r;
}

bool Jogo::visivel(uint32_t s, int usuario) const {
    if ((int)s < apagadas) return false;
    uint32_t u = sessoes[s].usuarios;
    return usuario == TODOS ? true : usuario == SEM_USUARIO ? u == 0 : (u >> usuario & 1) != 0;
}

Resumo Jogo::resumo(int de, int ate, int usuario) const {
    Resumo r;
    int ultimoDia = SEM_DIA;
    std::vector<bool> vista(sessoes.size());
    for (const Fatia &f : fatias) {
        if ((de != SEM_DIA && f.dia < de) || (ate != SEM_DIA && f.dia > ate) || !visivel(f.sessao, usuario))
            continue;
        if (f.dia != ultimoDia) r.dias++;
        ultimoDia = f.dia;
        r.segundos += f.segundos;
        if (vista[f.sessao]) continue;
        vista[f.sessao] = true;
        const Sessao &s = sessoes[f.sessao];
        r.primeira = r.sessoes ? std::min(r.primeira, s.inicio) : s.inicio;
        r.ultima = r.sessoes ? std::max(r.ultima, s.fim) : s.fim;
        r.sessoes++;
    }
    return r;
}

void Jogo::atualizar(int usuario) {
    dias.clear();
    for (const Fatia &f : fatias) {
        if (!visivel(f.sessao, usuario)) continue;
        if (dias.empty() || dias.back().dia != f.dia) dias.push_back({f.dia, 0, 0});
        dias.back().sessoes++;
        dias.back().segundos += f.segundos;
    }
    total = resumo(SEM_DIA, SEM_DIA, usuario);
    prazo = temMarca() ? resumo(marcaInicio, marcaFim, usuario) : Resumo();
}

std::vector<Fatia> Jogo::fatiasDoDia(int dia, int usuario) const {
    std::vector<Fatia> r;
    for (const Fatia &f : fatias)
        if (f.dia == dia && visivel(f.sessao, usuario)) r.push_back(f);
    return r;
}

void Jogo::apagar(int quantas) { apagadas = std::max(0, std::min(quantas, (int)sessoes.size())); }

int Jogo::sessoesAntesDe(int dia) const {
    int n = apagadas;
    while (n < (int)sessoes.size() && diaDe(sessoes[(size_t)n].inicio) < dia) n++;
    return n;
}

uint64_t Jogo::corte() const { return apagadas ? sessoes[(size_t)apagadas - 1].inicioUtc : 0; }

void Jogo::aplicarCorte(uint64_t utc, int quantas) {
    apagar(0);
    if (!utc) return;
    if (quantas > 0 && quantas <= (int)sessoes.size() && sessoes[(size_t)quantas - 1].inicioUtc == utc)
        return apagar(quantas);
    for (size_t i = 0; i < sessoes.size(); i++)
        if (sessoes[i].inicioUtc == utc) return apagar((int)i + 1);
    size_t n = 0;
    while (n < sessoes.size() && sessoes[n].inicioUtc < utc) n++;
    apagar((int)n);
}

void Leitor::somar(Jogo &j, uint32_t sessao, int64_t inicio, int64_t segundos) {
    do {
        int dia = diaDe(inicio);
        int64_t parte = std::min(((int64_t)dia + 1) * SEG_DIA - inicio, segundos);
        if (!j.fatias.empty() && j.fatias.back().sessao == sessao && j.fatias.back().dia == dia)
            j.fatias.back().segundos += (uint32_t)parte;
        else
            j.fatias.push_back({dia, sessao, (uint32_t)parte});
        inicio += parte;
        segundos -= parte;
    } while (segundos > 0);
}

void Leitor::conta(const uint8_t *e) {
    uint8_t tipo = e[0x18];
    if (tipo > 1) return;
    uint64_t id = tituloEm(e + 0x10);
    auto it = abertos_.find(id ? id : atual_);
    if (it == abertos_.end() || it->second.sessao < 0) return;
    Uid uid;
    std::memcpy(uid.data(), e, uid.size());
    if (uid == Uid{}) return;
    size_t u = (size_t)(std::find(usuarios.begin(), usuarios.end(), uid) - usuarios.begin());
    if (u == usuarios.size()) {
        if (u >= (size_t)MAX_USUARIOS) return;
        usuarios.push_back(uid);
    }
    it->second.jogo.sessoes[(size_t)it->second.sessao].usuarios |= 1u << u;
}

void Leitor::evento(const uint8_t *e) {
    if (e[0x1C] == 1) return conta(e);
    if (e[0x1C] != 0 || e[0x0C] != 1 || e[0x0E] != 0) return;
    uint64_t id = tituloEm(e);
    uint8_t acao = e[0x0F];
    uint64_t hora = ler<uint64_t>(e + 0x20), continuo = ler<uint64_t>(e + 0x30);
    if (acao > 6 || hora > HORA_MAX) return;
    int64_t local = (int64_t)hora + fuso_(hora);

    Aberto &a = abertos_[id];
    Jogo &j = a.jogo;
    j.id = id;
    if (acao == 0 || a.sessao < 0) {
        a.sessao = (int)j.sessoes.size();
        a.foco = false;
        Sessao s;
        s.inicioUtc = hora;
        s.inicio = s.fim = local;
        j.sessoes.push_back(s);
        somar(j, (uint32_t)a.sessao, local, 0);
    }
    Sessao &s = j.sessoes[(size_t)a.sessao];
    s.fim = local;
    if (acao == 0 || acao == 2) atual_ = id;
    if (acao == 2) {
        a.foco = true;
        a.focoHora = hora;
        a.focoContinuo = continuo;
        return;
    }
    if (a.foco && continuo >= a.focoContinuo && continuo - a.focoContinuo <= FOCO_MAX) {
        int64_t seg = (int64_t)(continuo - a.focoContinuo);
        s.segundos += (uint32_t)seg;
        somar(j, (uint32_t)a.sessao, (int64_t)a.focoHora + fuso_(a.focoHora), seg);
    }
    a.foco = false;
    if (acao == 1 || acao == 5 || acao == 6) {
        a.sessao = -1;
        if (atual_ == id) atual_ = 0;
    }
}

std::vector<Jogo> Leitor::terminar() {
    std::vector<Jogo> r;
    r.reserve(abertos_.size());
    for (auto &p : abertos_) {
        Jogo &j = p.second.jogo;
        if (j.sessoes.empty()) continue;
        j.aberto = p.first == atual_ && p.second.sessao >= 0;
        std::sort(j.fatias.begin(), j.fatias.end(), [](const Fatia &a, const Fatia &b) {
            return a.dia != b.dia ? a.dia < b.dia : a.sessao < b.sessao;
        });
        size_t n = 0;
        for (const Fatia &f : j.fatias) {
            if (n && j.fatias[n - 1].dia == f.dia && j.fatias[n - 1].sessao == f.sessao)
                j.fatias[n - 1].segundos += f.segundos;
            else
                j.fatias[n++] = f;
        }
        j.fatias.resize(n);
        j.fatias.shrink_to_fit();
        j.sessoes.shrink_to_fit();
        r.push_back(std::move(j));
    }
    abertos_.clear();
    atual_ = 0;
    return r;
}
