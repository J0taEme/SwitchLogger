#include <cstdio>
#include <cstring>
#include <ctime>
#include "registro.hpp"
static int64_t fuso(uint64_t t) { time_t x = (time_t)t; tm m; localtime_r(&x, &m); return m.tm_gmtoff; }
int main(int, char **a) {
    FILE *f = fopen(a[1], "rb"); uint32_t h[2]; uint8_t e[56]; Leitor l(fuso);
    if (!f || fread(h, 4, 2, f) != 2) return 1;
    for (uint32_t i = 0; i < h[1] && fread(e, 56, 1, f) == 1; i++) l.evento(e);
    fclose(f);
    auto js = l.terminar(); int64_t dias = 0, tot = 0, sess = 0; size_t mem = 0;
    for (auto &j : js) { j.atualizar(TODOS); int64_t s = 0; for (auto &d : j.dias) s += d.segundos; int64_t q = 0; for (auto &x : j.sessoes) q += x.segundos;
        if (s != j.total.segundos || q != s) { puts("DIFERENCA"); return 2; }
        printf("%016llX %lld %d\n", (unsigned long long)j.id, (long long)s, j.total.sessoes); tot += s; dias += (int64_t)j.dias.size(); mem += j.sessoes.capacity() * sizeof(Sessao) + j.fatias.capacity() * sizeof(Fatia); }
    for (int u = SEM_USUARIO; u < (int)l.usuarios.size(); u++) { sess = tot = 0; for (auto &j : js) { j.atualizar(u); tot += j.total.segundos; sess += j.total.sessoes; } fprintf(stderr, "filtro %d: %.1fh %lld sessoes\n", u, (double)tot / 3600, (long long)sess); }
    fprintf(stderr, "dias-jogo %lld, memoria dos dados %zu KB\n", (long long)dias, mem / 1024); }
