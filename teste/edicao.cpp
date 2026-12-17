#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <random>
#include <set>
#include "arquivos.hpp"
static int64_t fuso(uint64_t t) { time_t x = (time_t)t; tm m; localtime_r(&x, &m); return m.tm_gmtoff; }
static std::vector<uint8_t> log_; static uint32_t total_;
static std::vector<Jogo> ler(uint32_t ate, size_t &nu) { Leitor l(fuso); for (uint32_t i = 0; i < ate; i++) l.evento(&log_[8 + 56 * (size_t)i]); nu = l.usuarios.size(); return l.terminar(); }
#define EXIGE(c) do { if (!(c)) { printf("FALHOU linha %d: %s (rodada %d, jogo %016llX)\n", __LINE__, #c, rodada, (unsigned long long)j.id); exit(1); } } while (0)
struct Modelo { size_t escondidas = 0; int de = SEM_DIA, ate = SEM_DIA; };
int main(int, char **a) {
    FILE *f = fopen(a[1], "rb"); if (!f) return 2; fseek(f, 0, SEEK_END); log_.resize((size_t)ftell(f)); rewind(f);
    if (fread(log_.data(), 1, log_.size(), f) != log_.size()) return 2; fclose(f); memcpy(&total_, &log_[4], 4);
    const std::vector<uint8_t> copia = log_;
    std::mt19937 r((unsigned)atoi(a[3])); auto ate = [&](int n) { return (int)(r() % (unsigned)n); };
    long ops[7] = {}, conferidos = 0;
    for (int rodada = 0; rodada < atoi(a[4]); rodada++) {
        std::string pasta = a[2]; remove((pasta + "/marcas.txt").c_str());
        std::map<uint64_t, Modelo> modelo; uint32_t lidos = total_ / 4 + r() % (total_ / 2); size_t nu; int usuario = TODOS;
        auto jogos = ler(lidos, nu); Arquivos arq(pasta); arq.lerMarcas(jogos);
        for (int passo = 0; passo < 60; passo++) {
            Jogo &j = jogos[(size_t)ate((int)jogos.size())]; Modelo &m = modelo[j.id]; int op = ate(7); ops[op]++; j.atualizar(usuario);
            int dia = j.dias.empty() ? SEM_DIA : j.dias[(size_t)ate((int)j.dias.size())].dia;
            switch (op) {
                case 0: j.apagar((int)j.sessoes.size()); j.marcaInicio = j.marcaFim = SEM_DIA; m = {j.sessoes.size(), SEM_DIA, SEM_DIA}; break;
                case 1: if (dia == SEM_DIA) break; j.apagar(j.sessoesAntesDe(dia)); j.marcaInicio = j.marcaFim = SEM_DIA; m.de = m.ate = SEM_DIA;
                    while (m.escondidas < j.sessoes.size() && diaDe(j.sessoes[m.escondidas].inicio) < dia) m.escondidas++; break;
                case 2: j.apagar(0); j.marcaInicio = j.marcaFim = SEM_DIA; m = Modelo(); break;
                case 3: if (dia == SEM_DIA) break; j.marcaInicio = m.de = dia; if (m.ate != SEM_DIA && m.ate < dia) j.marcaFim = m.ate = SEM_DIA; break;
                case 4: if (dia == SEM_DIA) break; j.marcaFim = m.ate = dia; if (m.de != SEM_DIA && m.de > dia) j.marcaInicio = m.de = SEM_DIA; break;
                case 5: usuario = ate((int)nu + 2) - 2; break;
                case 6: { uint64_t id = j.id; (void)id; if (!arq.salvarMarcas(jogos)) return 3; lidos += r() % (total_ - lidos + 1) / 4; jogos = ler(lidos, nu); arq = Arquivos(pasta); arq.lerMarcas(jogos); break; }
            }
            for (Jogo &k : jogos) { Jogo &j2 = k; Jogo &j = j2; const Modelo &q = modelo[j.id]; j.atualizar(usuario);
                EXIGE((size_t)j.apagadas == q.escondidas); EXIGE(j.marcaInicio == q.de && j.marcaFim == q.ate);
                int64_t seg = 0, pz = 0, prim = INT64_MAX, ult = INT64_MIN; int n = 0; std::map<int, int64_t> dias; std::set<uint32_t> sp;
                for (size_t s = q.escondidas; s < j.sessoes.size(); s++) { uint32_t u = j.sessoes[s].usuarios; if (usuario == SEM_USUARIO ? u != 0 : usuario >= 0 && !(u >> usuario & 1)) continue; n++; seg += j.sessoes[s].segundos; prim = std::min(prim, j.sessoes[s].inicio); ult = std::max(ult, j.sessoes[s].fim);
                    for (auto &x : j.fatias) if (x.sessao == s) { dias[x.dia] += x.segundos; if ((q.de == SEM_DIA || x.dia >= q.de) && (q.ate == SEM_DIA || x.dia <= q.ate)) pz += x.segundos; } }
                EXIGE(j.total.segundos == seg && j.total.sessoes == n); if (n) EXIGE(j.total.primeira == prim && j.total.ultima == ult);
                EXIGE(j.dias.size() == dias.size()); for (auto &d : j.dias) EXIGE(dias.count(d.dia) && dias[d.dia] == d.segundos);
                if (j.temMarca()) EXIGE(j.prazo.segundos == pz);
                conferidos++; }
        }
    }
    if (copia != log_) { puts("O REGISTRO MUDOU"); return 4; }
    printf("ok: apagar tudo %ld, apagar antes do dia %ld, restaurar %ld, comeco %ld, fim %ld, usuario %ld, salvar+reabrir+jogar %ld; %ld conferencias\n", ops[0], ops[1], ops[2], ops[3], ops[4], ops[5], ops[6], conferidos);
}
