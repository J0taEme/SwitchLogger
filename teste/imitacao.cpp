#include <switch.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <random>
#include <string>
#include <vector>
static std::vector<u8> d; static s32 n; static std::string teclas; static size_t k; static u64 tecla;
static int servicos, quadros, abertos; static std::mt19937 rng; static bool falhas;
static bool falha(int um_em = 4) { return falhas && rng() % (unsigned)um_em == 0; }
struct Ini { Ini() {
    if (const char *c = getenv("DADOS")) { FILE *f = fopen(c, "rb"); if (f) { fseek(f, 0, SEEK_END); d.resize((size_t)ftell(f)); rewind(f); if (fread(d.data(), 1, d.size(), f) != d.size()) abort(); fclose(f); memcpy(&n, &d[4], 4); } }
    if (const char *c = getenv("LIMITE")) n = atoi(c);
    if (const char *c = getenv("FALHAS")) { falhas = true; rng.seed((unsigned)atoi(c)); }
    if (const char *c = getenv("TECLAS")) teclas = c; }
  ~Ini() { if (servicos || abertos) { fprintf(stderr, "VAZAMENTO servicos=%d quadros=%d\n", servicos, abertos); _Exit(9); } if (getenv("CONTA")) fprintf(stderr, "quadros desenhados: %d\n", quadros); } } ini;
void padConfigureInput(u32, u32) {} void padInitializeDefault(PadState *) {} void svcSleepThread(s64) {}
#include <deque>
static std::deque<std::array<int, 3>> tq;
static void toque(const std::string &s) {
    int a, b, c, d;
    if (s[0] == 'T' && sscanf(s.c_str() + 1, "%d,%d", &a, &b) == 2) { tq.push_back({1, a, b}); tq.push_back({1, a, b}); }
    else if (s[0] == 'D' && sscanf(s.c_str() + 1, "%d,%d,%d,%d", &a, &b, &c, &d) == 4) {
        int n = std::max(abs(c - a), abs(d - b)) / 8 + 1;
        for (int i = 0; i <= n; i++) tq.push_back({1, a + (c - a) * i / n, b + (d - b) * i / n});
    } else abort();
    tq.push_back({0, 0, 0}); }
void hidInitializeTouchScreen() {}
size_t hidGetTouchScreenStates(HidTouchScreenState *s, size_t) { s->count = 0; if (!tq.empty()) { auto e = tq.front(); tq.pop_front(); if (e[0]) { s->count = 1; s->touches[0].x = (u32)e[1]; s->touches[0].y = (u32)e[2]; } } return 1; }
void padUpdate(PadState *) { static int q; tecla = 0; if (!tq.empty() || ++q % 2 || k >= teclas.size()) return;
    if (teclas[k] == 'T' || teclas[k] == 'D') { size_t f = teclas.find(';', k); if (f == std::string::npos) abort(); toque(teclas.substr(k, f - k)); k = f + 1; return; }
    switch (teclas[k++]) { case 'a': tecla = 1; break; case 'b': tecla = 2; break; case 'x': tecla = 4; break; case 'y': tecla = 8; break; case 'l': tecla = 64; break; case 'r': tecla = 128; break; case '[': tecla = 256; break; case ']': tecla = 512; break; case '+': tecla = 1024; break; case '-': tecla = 2048; break; case '<': tecla = 4096; break; case 'u': tecla = 8192; break; case '>': tecla = 16384; break; case 'd': tecla = 32768; break; } }
u64 padGetButtonsDown(const PadState *) { return tecla; } u64 padGetButtons(const PadState *) { return tecla; }
bool appletMainLoop() { return k < teclas.size() || !tq.empty(); }
NWindow *nwindowGetDefault() { static NWindow w; return &w; }
Result framebufferCreate(Framebuffer *f, NWindow *, u32, u32, u32, u32) { if (falha(40)) return 1; servicos++; f->mem = nullptr; return 0; }
Result framebufferMakeLinear(Framebuffer *f) { if (falha(40)) return 1; f->mem = malloc(1280 * 720 * 4); return 0; }
void *framebufferBegin(Framebuffer *f, u32 *p) { if (abertos++) abort(); *p = 1280 * 4; return f->mem; }
void framebufferEnd(Framebuffer *f) { if (--abertos) abort(); quadros++; if (const char *c = getenv("FOTO")) { FILE *o = fopen(c, "wb"); fprintf(o, "P6 1280 720 255\n"); const u8 *p = (u8 *)f->mem; for (int i = 0; i < 1280 * 720; i++) fwrite(p + i * 4, 1, 3, o); fclose(o); } }
void framebufferClose(Framebuffer *f) { servicos--; free(f->mem); }
#define SERVICO(nome) Result nome##Initialize() { if (falha()) return 0x1234; servicos++; return 0; } void nome##Exit() { servicos--; }
SERVICO(pdmqry) SERVICO(ns) SERVICO(set)
Result setGetSystemLanguage(u64 *c) { if (falha()) return 1; const char *s = getenv("IDIOMA"); *c = 0; strncpy((char *)c, s ? s : "pt-BR", 8); return 0; }
Result romfsInit() { if (falha()) return 1; servicos++; return 0; } Result romfsExit() { servicos--; return 0; }
Result accountInitialize(AccountServiceType) { if (falha()) return 1; servicos++; return 0; } void accountExit() { servicos--; }
Result accountGetProfile(AccountProfile *, AccountUid u) { if (falha() || u.uid[0] != 0x1111111122222222) return 1; servicos++; return 0; }
Result accountProfileGet(AccountProfile *, AccountUserData *, AccountProfileBase *b) { if (falha()) return 1; strcpy(b->nickname, "Ana"); return 0; } void accountProfileClose(AccountProfile *) { servicos--; }
Result pdmqryGetAvailablePlayEventRange(s32 *t, s32 *a, s32 *b) { if (falha()) return 2; *t = n; *a = 0; *b = n - 1; return 0; }
Result pdmqryQueryPlayEvent(s32 i, PdmPlayEvent *e, s32 c, s32 *o) { if (falha(60)) { if (rng() % 2) return 3; *o = 0; return 0; } s32 m = c < n - i ? c : n - i; if (m < 0) m = 0; if (m) memcpy((void *)e, &d[8 + 56 * (size_t)i], 56 * (size_t)m); *o = m; return 0; }
Result nsGetApplicationControlData(NsApplicationControlSource, u64 id, NsApplicationControlData *x, size_t, u64 *t) {
    const char *s = id == 0x0100F43008C44000 ? "Pokémon™ Legends: Z-A" : id == 0x0100F0400F202000 ? "No More Heroes" : id == 0x0100770008DD8000 ? "モンスター" : id == 0x01007EF00011E000 ? "The Legend of Zelda™: Breath of the Wild™" : nullptr;
    char p[24]; snprintf(p, sizeof p, "%016llX", (unsigned long long)id); const char *d = getenv("DESINSTALADOS");
    if (falha() || (d && strstr(d, p))) return 1;
    memset((void *)x, 0, sizeof *x); if (s) strcpy(x->nacp.lang[0].name, s);
    if (id == 0x0100770008DD8000) strcpy(x->nacp.lang[3].name, "Monster Hunter Generations Ultimate");
    size_t n = 0;
    if (const char *c = getenv("CAPAS")) { char p[300]; snprintf(p, sizeof p, "%s/%016llX.jpg", c, (unsigned long long)id); if (FILE *f = fopen(p, "rb")) { n = fread(x->icon, 1, sizeof x->icon, f); fclose(f); } }
    if (falhas && n) for (unsigned i = rng() % 8; i--;) x->icon[rng() % n] = (u8)rng();
    *t = falha(10) ? rng() % 0x30000 : sizeof x->nacp + n; return 0; }
Result nsIsAnyApplicationEntityInstalled(u64 id, bool *o) { if (falha()) return 1; char p[24]; snprintf(p, sizeof p, "%016llX", (unsigned long long)id); const char *d = getenv("DESINSTALADOS"); *o = !(d && strstr(d, p)); return 0; }
Result nacpGetLanguageEntry(NacpStruct *x, NacpLanguageEntry **e) { if (falha()) return 1; *e = &x->lang[0]; return 0; }
Result timeToCalendarTimeWithMyRule(u64 t, TimeCalendarTime *, TimeCalendarAdditionalInfo *i) { if (falha(50)) return 1; time_t x = (time_t)t; tm m; localtime_r(&x, &m); i->offset = (s32)m.tm_gmtoff; return 0; }
Result timeGetCurrentTime(TimeType, u64 *t) { if (falha()) return 1; *t = 1797520000; return 0; }
