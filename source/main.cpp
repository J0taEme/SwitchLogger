#include <switch.h>
#include <strings.h>
#include <sys/stat.h>

#include <algorithm>
#include <cinttypes>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>
#include <vector>

#include "arquivos.hpp"
#include "idioma.hpp"
#include "icones.hpp"
#include "imagem.hpp"
#include "registro.hpp"
#include "tela.hpp"

static_assert(sizeof(PdmPlayEvent) == TAM_EVENTO, "o formato de PdmPlayEvent mudou");

#ifndef RAIZ
#define RAIZ "sdmc:/config"
#endif
#ifndef TITULOS
#define TITULOS "romfs:/titulos.txt"
#endif

namespace {

constexpr Cor hex(uint32_t c) { return rgb(c >> 16 & 255, c >> 8 & 255, c & 255); }
constexpr Cor FUNDO = hex(0x1a1c2c), BARRA = hex(0x333c57), LINHA = hex(0x3b5dc9), TEXTO = hex(0xf4f4f4),
              FRACO = hex(0x94b0c2), FORTE = hex(0xffcd75), BOTAO = hex(0x566c86), ALERTA = hex(0xef7d57),
              DETALHE = hex(0x41a6f6), TRILHO = hex(0x29366f);
constexpr int ALT = 38, ESQ = 40, DIR = Tela::L - 40;
constexpr int Y_LISTA = 116, N_LISTA = 10, ALT_LISTA = 54, Y_DIAS = 378, N_DIAS = 7, Y_DIA = 190, N_DIA = 12;
constexpr int MINI = 48, CAPA = 208;

std::string fmt(const char *f, ...) __attribute__((format(printf, 1, 2)));
std::string fmt(const char *f, ...) {
    char b[320];
    va_list v;
    va_start(v, f);
    vsnprintf(b, sizeof b, f, v);
    va_end(v);
    return b;
}

constexpr u64 TOQUE = 1ull << 63;

void seguir(int &ini, int pos, int n, int cap) {
    ini = std::max(0, std::min(ini, n - cap));
    if (pos < ini) ini = pos;
    if (pos >= ini + cap) ini = pos - cap + 1;
}

void barraDeRolagem(Tela &t, int y, int alt, int ini, int n, int cap) {
    if (n <= cap) return;
    constexpr int XB = Tela::L - 14;
    const int h = std::max(28, alt * cap / n), ty = y + (alt - h) * ini / (n - cap);
    t.cartao(XB, y, 6, alt, 3, TRILHO);
    t.cartao(XB, ty, 6, h, 3, FRACO);
}

u64 botaoDaTecla(const std::string &k) {
    if (k == "A") return HidNpadButton_A;
    if (k == "B") return HidNpadButton_B;
    if (k == "X") return HidNpadButton_X;
    if (k == "Y") return HidNpadButton_Y;
    if (k == "+") return HidNpadButton_Plus;
    if (k == "-") return HidNpadButton_Minus;
    if (k == "L") return HidNpadButton_L;
    if (k == "R") return HidNpadButton_R;
    if (k == "ZL") return HidNpadButton_ZL;
    if (k == "ZR") return HidNpadButton_ZR;
    return 0;
}

std::string quantos(int n, const char *umPt, const char *variosPt, const char *umEn, const char *variosEn) {
    return fmt("%d %s", n, n == 1 ? tr(umPt, umEn) : tr(variosPt, variosEn));
}
std::string nSessoes(int n) { return quantos(n, "sessão", "sessões", "session", "sessions"); }
std::string nDias(int n) { return quantos(n, "dia", "dias", "day", "days"); }
std::string nJogos(int n) { return quantos(n, "jogo", "jogos", "game", "games"); }

Idioma idiomaDoConsole() {
    u64 codigo = 0;
    bool ok = R_SUCCEEDED(setInitialize());
    if (ok) {
        ok = R_SUCCEEDED(setGetSystemLanguage(&codigo));
        setExit();
    }
    char c[sizeof codigo + 1] = {};
    std::memcpy(c, &codigo, sizeof codigo);
    return ok && (std::strcmp(c, "pt-BR") == 0 || std::strcmp(c, "pt") == 0) ? Idioma::PT : Idioma::EN;
}

class App {
public:
    int rodar();

private:
    Tela abrirQuadro(const std::string &titulo, const std::string &direita);
    void fecharQuadro(Tela &t, const char *const (*ajuda)[2], int n);
    void desenharCapa(Tela &t, int x, int y, int lado, const Jogo &j, const Imagem &i) const;
    void progresso(const char *etapa, int feito, int total);
    u64 esperarBotao(bool umaVez = false);
    u64 lerToque();
    u64 resolverToque(int x, int y);
    u64 tratarToque(u64 b, int &pos, int &ini, int n, int cap, bool direto);
    void definirLista(int y0, int alt, int ini, int vis, int n, int cap) { lista_ = {Tela::L - 22, y0, alt, vis, cap, ini, n}; }
    void zona(int x, int y, int l, int a, int id) { zonas_.push_back({x, y, l, a, 0, id}); }
    static bool mover(int &pos, int total, int pagina, u64 b);

    Result carregar();
    void buscarNomes();
    bool lerDados(uint64_t id, size_t &tam);
    Imagem lerCapa(uint64_t id);
    void buscarUsuarios(const std::vector<Leitor::Uid> &uids);
    void filtrar();
    void ordenar();
    void salvar() {
        if (!incompleto_) erroAoSalvar_ = !arquivos_.salvarMarcas(jogos_);
    }
    Jogo &jogo(size_t i) { return jogos_[ordem_[i]]; }
    std::string nomeFiltro() const;
    std::string nomeUsuario(size_t i) const;
    std::string aviso() const;
    bool trocarUsuario(u64 b);
    int hoje() const;

    void telaLista();
    void telaJogo(Jogo &j);
    void telaDia(const Jogo &j, int dia);
    bool menuApagar(Jogo &j, int dia);
    void telaErro(const std::string &a, const std::string &b);

    struct Zona {
        int x, y, l, a;
        u64 botao;
        int id;
    };
    struct Lista {
        int x1 = 0, y0 = 0, alt = 0, vis = 0, cap = 0, ini = 0, n = 0;
    };
    enum class Toque { Nada, Linha, Rolar, RolarPara, Zona };
    enum Modo { TOCAR, ROLAR_LISTA, ROLAR_BARRA };
    std::vector<Zona> zonas_;
    Lista lista_;
    Toque toque_ = Toque::Nada;
    int toqueValor_ = 0;
    bool tocando_ = false, moveu_ = false;
    Modo modo_ = TOCAR;
    int x0_ = 0, y0_ = 0, ya_ = 0, acum_ = 0, barraIni_ = -1;

    Framebuffer fb_{};
    PadState pad_{};
    u64 direcao_ = 0;
    int quadros_ = 0;
    bool sair_ = false;

    struct Mini {
        Imagem img;
        bool tentou = false;
    };
    std::vector<Mini> minis_;
    struct Liberar {
        void operator()(void *p) const { free(p); }
    };
    std::unique_ptr<NsApplicationControlData, Liberar> dados_;
    bool ns_ = false;

    Arquivos arquivos_{RAIZ "/switchlogger"};
    std::vector<Jogo> jogos_;
    std::vector<size_t> ordem_;
    std::vector<std::string> usuarios_;
    std::vector<int> anonimos_;
    int usuario_ = TODOS, criterio_ = 0;
    enum class Vista { INSTALADOS, NAO_INSTALADOS, APAGADOS };
    Vista vista_ = Vista::INSTALADOS;
    bool lixeira() const { return vista_ == Vista::APAGADOS; }
    const char *nomeVista(Vista v) const {
        return v == Vista::INSTALADOS ? tr("Instalados", "Installed")
               : v == Vista::NAO_INSTALADOS ? tr("Não instalados", "Not installed")
                                            : tr("Apagados", "Reset games");
    }
    static Vista proxima(Vista v) { return v == Vista::INSTALADOS ? Vista::NAO_INSTALADOS : v == Vista::NAO_INSTALADOS ? Vista::APAGADOS : Vista::INSTALADOS; }
    bool temSemUsuario_ = false, erroAoSalvar_ = false, incompleto_ = false;
};

Tela App::abrirQuadro(const std::string &titulo, const std::string &direita) {
    u32 passo = 0;
    auto *mem = static_cast<uint8_t *>(framebufferBegin(&fb_, &passo));
    Tela t{mem, passo};
    zonas_.clear();
    lista_ = {};
    t.retangulo(0, 0, Tela::L, Tela::A, FUNDO);
    t.retangulo(0, 0, Tela::L, 63, BARRA);
    t.retangulo(0, 63, Tela::L, 3, DETALHE);
    int l = larguraTexto(fonteTexto, direita.c_str());
    t.texto(ESQ, 15, fonteTitulo, TEXTO, titulo, DIR - ESQ - l - 30);
    t.direita(DIR, 20, fonteTexto, FRACO, direita);
    return t;
}

void App::fecharQuadro(Tela &t, const char *const (*ajuda)[2], int n) {
    t.retangulo(0, 666, Tela::L, 54, BARRA);
    int x = ESQ;
    for (int i = 0; i < n; i++) {
        std::vector<const Imagem *> icones;
        std::vector<std::string> partes;
        const std::string teclas = ajuda[i][0];
        for (size_t de = 0, ate; de <= teclas.size(); de = ate + 1) {
            ate = std::min(teclas.find('/', de), teclas.size());
            partes.push_back(teclas.substr(de, ate - de));
            icones.push_back(&icone(partes.back().c_str()));
        }
        std::vector<int> xs;
        if (std::any_of(icones.begin(), icones.end(), [](const Imagem *m) { return m->vazia(); })) {
            int l = larguraTexto(fonteTexto, ajuda[i][0]) + 16;
            t.cartao(x, 678, l, 31, 8, BOTAO);
            t.texto(x + 8, 680, fonteTexto, TEXTO, ajuda[i][0]);
            xs = {x};
            partes = {partes.back()};
            x += l;
        } else {
            for (const Imagem *m : icones) {
                xs.push_back(x);
                t.imagemComAlfa(x, 676, *m);
                x += TAM_ICONE + 2;
            }
            x -= 2;
        }
        const int fim = t.texto(x + 8, 680, fonteTexto, FRACO, ajuda[i][1]);
        for (size_t j = 0; j < xs.size(); j++) {
            const int de = xs[j] - (j ? 0 : 6), ate = j + 1 < xs.size() ? xs[j + 1] : fim + 10;
            zonas_.push_back({de, 666, ate - de, 54, botaoDaTecla(partes[j]), 0});
        }
        x = fim + 18;
    }
    framebufferEnd(&fb_);
}

void App::desenharCapa(Tela &t, int x, int y, int lado, const Jogo &j, const Imagem &i) const {
    if (!i.vazia()) return t.imagem(x + (lado - i.larg) / 2, y + (lado - i.alt) / 2, i);
    static const Cor cores[] = {hex(0x29366f), hex(0x5d275d), hex(0x257179), hex(0xb13e53)};
    t.cartao(x, y, lado, lado, lado / 8, cores[(j.id >> 13) % 4]);
    const char *p = j.nome.c_str();
    lerUtf8(p);
    std::string inicial(j.nome.c_str(), (size_t)(p - j.nome.c_str()));
    t.texto(x + (lado - larguraTexto(fonteTitulo, inicial.c_str())) / 2, y + lado / 2 - 18, fonteTitulo, TEXTO, inicial);
}

void App::progresso(const char *etapa, int feito, int total) {
    Tela t = abrirQuadro("SwitchLogger", "");
    t.texto(ESQ, 300, fonteTexto, TEXTO, etapa);
    t.cartao(ESQ, 344, DIR - ESQ, 12, 6, BARRA);
    if (total > 0) t.cartao(ESQ, 344, (int)((int64_t)(DIR - ESQ) * std::min(feito, total) / total), 12, 6, FORTE);
    fecharQuadro(t, nullptr, 0);
}

u64 App::esperarBotao(bool umaVez) {
    constexpr u64 DIRECOES = HidNpadButton_AnyUp | HidNpadButton_AnyDown | HidNpadButton_AnyLeft | HidNpadButton_AnyRight;
    while (!sair_) {
        if (!appletMainLoop()) {
            sair_ = true;
            break;
        }
        padUpdate(&pad_);
        u64 novos = padGetButtonsDown(&pad_);
        u64 dir = padGetButtons(&pad_) & DIRECOES;
        quadros_ = dir && dir == direcao_ ? quadros_ + 1 : 0;
        direcao_ = dir;
        if (quadros_ > 20 && quadros_ % 4 == 0) novos |= dir;
        novos |= lerToque();
        if (novos || umaVez) return novos;
        svcSleepThread(16'000'000);
    }
    return 0;
}

u64 App::lerToque() {
    HidTouchScreenState st = {};
    if (hidGetTouchScreenStates(&st, 1) < 1) return 0;
    if (st.count < 1) {
        if (!tocando_) return 0;
        tocando_ = false;
        return moveu_ || modo_ == ROLAR_BARRA ? 0 : resolverToque(x0_, y0_);
    }
    const int x = (int)st.touches[0].x, y = (int)st.touches[0].y;
    const Lista &l = lista_;
    if (!tocando_) {
        tocando_ = true;
        moveu_ = false;
        x0_ = x;
        y0_ = ya_ = y;
        acum_ = 0;
        barraIni_ = -1;
        const bool naAltura = l.vis && y >= l.y0 && y < l.y0 + l.vis * l.alt;
        modo_ = naAltura && x >= l.x1 ? ROLAR_BARRA : naAltura ? ROLAR_LISTA : TOCAR;
        if (modo_ != ROLAR_BARRA) return 0;
    }
    if (std::abs(x - x0_) > 20 || std::abs(y - y0_) > 20) moveu_ = true;
    if (modo_ == ROLAR_LISTA) {
        acum_ += y - ya_;
        ya_ = y;
        const int linhas = acum_ / l.alt;
        if (!linhas) return 0;
        acum_ -= linhas * l.alt;
        toque_ = Toque::Rolar;
        toqueValor_ = -linhas;
        return TOQUE;
    }
    if (modo_ == ROLAR_BARRA && l.n > l.cap) {
        moveu_ = true;
        const int span = l.vis * l.alt;
        const int ini = std::max(0, std::min((int)(((int64_t)(y - l.y0) * (l.n - l.cap) + span / 2) / span), l.n - l.cap));
        if (ini == barraIni_) return 0;
        barraIni_ = ini;
        toque_ = Toque::RolarPara;
        toqueValor_ = ini;
        return TOQUE;
    }
    return 0;
}

u64 App::resolverToque(int x, int y) {
    for (const Zona &z : zonas_) {
        if (x < z.x || x >= z.x + z.l || y < z.y || y >= z.y + z.a) continue;
        if (z.botao) return z.botao;
        toque_ = Toque::Zona;
        toqueValor_ = z.id;
        return TOQUE;
    }
    const Lista &l = lista_;
    if (l.vis && x < l.x1 && y >= l.y0 && y < l.y0 + l.vis * l.alt) {
        toque_ = Toque::Linha;
        toqueValor_ = l.ini + (y - l.y0) / l.alt;
        return TOQUE;
    }
    return 0;
}

u64 App::tratarToque(u64 b, int &pos, int &ini, int n, int cap, bool direto) {
    if (!(b & TOQUE)) return b;
    b &= ~TOQUE;
    if (n <= 0) return b;
    if (toque_ == Toque::Linha) {
        const bool igual = pos == toqueValor_;
        pos = std::max(0, std::min(toqueValor_, n - 1));
        return direto || igual ? b | HidNpadButton_A : b;
    }
    if (toque_ == Toque::Rolar) ini += toqueValor_;
    if (toque_ == Toque::RolarPara) ini = toqueValor_;
    ini = std::max(0, std::min(ini, std::max(0, n - cap)));
    pos = std::max(ini, std::min(pos, std::min(n - 1, ini + cap - 1)));
    return b;
}

bool App::mover(int &pos, int total, int pagina, u64 b) {
    int antes = pos;
    if (b & HidNpadButton_AnyDown) pos++;
    if (b & HidNpadButton_AnyUp) pos--;
    if (b & HidNpadButton_AnyRight) pos += pagina;
    if (b & HidNpadButton_AnyLeft) pos -= pagina;
    pos = std::max(0, std::min(pos, total - 1));
    return pos != antes;
}

int64_t fuso(uint64_t ts) {
    static uint64_t hora = UINT64_MAX;
    static int64_t valor = 0;
    if (ts / 3600 != hora) {
        TimeCalendarTime c;
        TimeCalendarAdditionalInfo i;
        hora = ts / 3600;
        if (R_SUCCEEDED(timeToCalendarTimeWithMyRule(ts, &c, &i))) valor = i.offset;
    }
    return valor;
}

int App::hoje() const {
    u64 agora = 0;
    if (R_FAILED(timeGetCurrentTime(TimeType_UserSystemClock, &agora))) agora = (u64)time(nullptr);
    return diaDe((int64_t)agora + fuso(agora));
}

Result App::carregar() {
    Result rc = pdmqryInitialize();
    if (R_FAILED(rc)) return rc;
    s32 total = 0, primeiro = 0, ultimo = 0;
    rc = pdmqryGetAvailablePlayEventRange(&total, &primeiro, &ultimo);
    if (R_FAILED(rc)) {
        pdmqryExit();
        return rc;
    }
    constexpr s32 LOTE = 1024;
    std::vector<PdmPlayEvent> ev((size_t)LOTE);
    Leitor leitor(fuso);
    s32 lidos = 0, mostrado = 0;
    while (lidos < total) {
        s32 n = 0;
        rc = pdmqryQueryPlayEvent(primeiro + lidos, ev.data(), LOTE, &n);
        if (R_FAILED(rc) || n <= 0) break;
        n = std::min(n, LOTE);
        for (s32 i = 0; i < n; i++) leitor.evento(reinterpret_cast<const uint8_t *>(&ev[(size_t)i]));
        lidos += n;
        if (lidos - mostrado >= total / 10) {
            mostrado = lidos;
            progresso(tr("Lendo o registro do console...", "Reading the console's play log..."), lidos, total);
        }
    }
    pdmqryExit();
    if (R_FAILED(rc) && lidos == 0) return rc;
    incompleto_ = lidos < total;
    jogos_ = leitor.terminar();
    buscarUsuarios(leitor.usuarios);
    for (const Jogo &j : jogos_)
        for (const Sessao &s : j.sessoes)
            if (!s.usuarios) temSemUsuario_ = true;
    return 0;
}

void App::buscarUsuarios(const std::vector<Leitor::Uid> &uids) {
    bool conta = R_SUCCEEDED(accountInitialize(AccountServiceType_System));
    int removidos = 0;
    for (const Leitor::Uid &u : uids) {
        uint32_t p[4];
        std::copy(u.begin(), u.end(), reinterpret_cast<uint8_t *>(p));
        AccountUid uid = {{(u64)p[0] << 32 | p[1], (u64)p[2] << 32 | p[3]}};
        std::string nome;
        int anonimo = 0;
        AccountProfile perfil;
        if (conta && R_SUCCEEDED(accountGetProfile(&perfil, uid))) {
            AccountProfileBase base = {};
            if (R_SUCCEEDED(accountProfileGet(&perfil, nullptr, &base))) {
                nome = limparNome(base.nickname, sizeof base.nickname);
                if (nome.empty()) anonimo = (int)usuarios_.size() + 1;
            }
            accountProfileClose(&perfil);
        }
        if (nome.empty() && !anonimo) anonimo = -(++removidos);
        usuarios_.push_back(nome);
        anonimos_.push_back(anonimo);
    }
    if (conta) accountExit();
}

std::string nomeDoNacp(NacpStruct &nacp) {
    NacpLanguageEntry *e = nullptr;
    if (R_SUCCEEDED(nacpGetLanguageEntry(&nacp, &e)) && e) {
        std::string n = limparNome(e->name, sizeof e->name);
        if (!n.empty()) return n;
    }
    constexpr size_t IDIOMAS = 16, TAM = sizeof(NacpLanguageEntry);
    static_assert(sizeof(NacpStruct) >= IDIOMAS * TAM && TAM == 0x300, "formato de NacpStruct mudou");
    const char *p = reinterpret_cast<const char *>(&nacp);
    for (size_t i = 0; i < IDIOMAS; i++) {
        std::string n = limparNome(p + i * TAM, 0x200);
        if (!n.empty()) return n;
    }
    return "";
}

bool App::lerDados(uint64_t id, size_t &tam) {
    u64 lido = 0;
    if (!ns_ || R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage, id, dados_.get(),
                                                     sizeof(NsApplicationControlData), &lido)) ||
        lido < sizeof(NacpStruct))
        return false;
    tam = std::min((size_t)lido - sizeof(NacpStruct), sizeof dados_->icon);
    return true;
}

Imagem App::lerCapa(uint64_t id) {
    size_t tam = 0;
    if (lerDados(id, tam)) {
        Imagem i = lerJpeg(dados_->icon, tam);
        if (!i.vazia()) {
            arquivos_.guardarCapa(id, dados_->icon, tam);
            return i;
        }
    }
    const std::vector<uint8_t> b = arquivos_.lerCapaGuardada(id, sizeof dados_->icon);
    return b.empty() ? Imagem() : lerJpeg(b.data(), b.size());
}

void App::buscarNomes() {
    arquivos_.lerNomes(jogos_);
    int faltam = (int)std::count_if(jogos_.begin(), jogos_.end(), [](const Jogo &j) { return j.nome.empty(); });

    int achados = 0, feitos = 0;
    const int total = (int)jogos_.size();
    for (Jogo &j : jogos_) {
        if (!ns_) break;
        if (feitos++ % 25 == 0) progresso(tr("Conferindo os jogos instalados...", "Checking installed games..."), feitos, total);
        bool instalado = true;
        if (R_SUCCEEDED(nsIsAnyApplicationEntityInstalled(j.id, &instalado))) j.instalado = instalado;
        size_t tam = 0;
        if (!j.nome.empty() || !lerDados(j.id, tam)) continue;
        j.nome = nomeDoNacp(dados_->nacp);
        if (!j.nome.empty()) achados++;
    }
    if (!faltam) return;
    if (achados) arquivos_.salvarNomes(jogos_);
    if (achados < faltam && R_SUCCEEDED(romfsInit())) {
        Arquivos::lerTitulos(TITULOS, jogos_);
        romfsExit();
    }
    for (Jogo &j : jogos_)
        if (j.nome.empty()) j.nome = fmt("%016" PRIX64, j.id);
}

void App::filtrar() {
    for (Jogo &j : jogos_) j.atualizar(usuario_);
    ordenar();
}

void App::ordenar() {
    ordem_.clear();
    for (size_t i = 0; i < jogos_.size(); i++) {
        const Jogo &j = jogos_[i];
        const bool ver = lixeira() ? j.tudoApagado() : j.total.sessoes > 0 && j.instalado == (vista_ == Vista::INSTALADOS);
        if (ver) ordem_.push_back(i);
    }
    std::stable_sort(ordem_.begin(), ordem_.end(), [this](size_t x, size_t y) {
        const Jogo &a = jogos_[x], &b = jogos_[y];
        if (criterio_ == 0) return a.total.ultima > b.total.ultima;
        if (criterio_ == 1) return a.total.segundos > b.total.segundos;
        return strcasecmp(a.nome.c_str(), b.nome.c_str()) < 0;
    });
}

std::string App::nomeUsuario(size_t i) const {
    int a = anonimos_[i];
    if (a > 0) return fmt(tr("Usuário %d", "User %d"), a);
    if (a < 0) return fmt(tr("Usuário removido %d", "Deleted user %d"), -a);
    return usuarios_[i];
}

std::string App::nomeFiltro() const {
    return usuario_ == TODOS         ? tr("Todos os usuários", "All users")
           : usuario_ == SEM_USUARIO ? tr("Sem usuário", "No user")
                                     : nomeUsuario((size_t)usuario_);
}

std::string App::aviso() const {
    return erroAoSalvar_ ? tr("Não consegui salvar no cartão SD.", "Could not save to the SD card.")
           : incompleto_ ? tr("Registro lido pela metade: mudanças não serão salvas.",
                              "Log only partly read: changes will not be saved.")
                         : "";
}

bool App::trocarUsuario(u64 b) {
    if (!(b & (HidNpadButton_ZL | HidNpadButton_ZR))) return false;
    std::vector<int> op = {TODOS};
    for (int i = 0; i < (int)usuarios_.size(); i++) op.push_back(i);
    if (temSemUsuario_) op.push_back(SEM_USUARIO);
    int n = (int)op.size(), i = (int)(std::find(op.begin(), op.end(), usuario_) - op.begin());
    usuario_ = op[(size_t)((i + (b & HidNpadButton_ZR ? 1 : n - 1)) % n)];
    filtrar();
    return true;
}

bool App::menuApagar(Jogo &j, int dia) {
    struct Opcao {
        std::string texto;
        int apagadas;
    };
    std::vector<Opcao> op = {{tr("Cancelar", "Cancel"), -1}};
    if (!j.tudoApagado())
        op.push_back({tr("Apagar tudo até agora (o jogo volta quando você jogar de novo)",
                         "Reset everything so far (the game comes back when you play it again)"),
                      (int)j.sessoes.size()});
    if (dia != SEM_DIA && j.sessoesAntesDe(dia) > j.apagadas)
        op.push_back({std::string(tr("Apagar só o que veio antes de ", "Reset only what came before ")) + textoDia(dia),
                      j.sessoesAntesDe(dia)});
    if (j.apagadas)
        op.push_back({std::string(tr("Restaurar o que foi apagado (", "Restore what was reset (")) + nSessoes(j.apagadas) + ")", 0});
    int pos = 0;
    while (!sair_) {
        const char *const ajuda[][2] = {{"A", tr("Confirmar", "Confirm")}, {"B", tr("Cancelar", "Cancel")}};
        Tela t = abrirQuadro(j.nome, tr("Apagar horas", "Reset hours"));
        t.texto(ESQ, 92, fonteTexto, TEXTO,
                tr("Muda só o que este app mostra, para todos os usuários. Dá para restaurar depois.",
                   "Only changes what this app shows, for all users. You can restore it later."));
        t.texto(ESQ, 124, fonteTexto, FRACO, tr("O registro do console não é alterado.", "The console's own log is not changed."));
        if (j.aberto)
            t.texto(ESQ, 156, fonteTexto, ALERTA,
                    tr("Este jogo parece estar aberto. Feche-o antes, ou o resto desta sessão também ficará escondido.",
                       "This game seems to be running. Close it first, or the rest of this session will also be hidden."));
        for (int i = 0; i < (int)op.size(); i++) {
            int y = 214 + i * 52;
            if (i == pos) t.cartao(ESQ - 16, y - 8, DIR - ESQ + 32, 44, 10, LINHA);
            t.texto(ESQ, y, fonteTexto, TEXTO, op[(size_t)i].texto, DIR - ESQ);
        }
        definirLista(206, 52, 0, (int)op.size(), (int)op.size(), (int)op.size());
        fecharQuadro(t, ajuda, 2);
        u64 b = esperarBotao();
        if (b & HidNpadButton_B) return false;
        int semRolagem = 0;
        b = tratarToque(b, pos, semRolagem, (int)op.size(), (int)op.size(), false);
        if (b & HidNpadButton_A) {
            int n = op[(size_t)pos].apagadas;
            if (n < 0) return false;
            j.apagar(n);
            j.marcaInicio = j.marcaFim = SEM_DIA;
            j.atualizar(usuario_);
            salvar();
            return true;
        }
        mover(pos, (int)op.size(), 1, b);
    }
    return false;
}

void App::telaDia(const Jogo &j, int dia) {
    const std::vector<Fatia> v = j.fatiasDoDia(dia, usuario_);
    int64_t soma = 0;
    for (const Fatia &f : v) soma += f.segundos;
    int pos = 0, janela = 0;
    while (!sair_) {
        const char *const ajuda[][2] = {{"B", tr("Voltar", "Back")}};
        Tela t = abrirQuadro(j.nome, nomeFiltro());
        int x = t.texto(ESQ, 92, fonteTitulo, TEXTO, textoDia(dia) + " (" + diaDaSemana(dia) + ")");
        t.texto(x + 30, 92, fonteTitulo, FORTE, textoDuracao(soma));
        t.texto(ESQ, 150, fonteTexto, FRACO, tr("Abriu", "Opened"));
        t.texto(300, 150, fonteTexto, FRACO, tr("Fechou", "Closed"));
        t.direita(720, 150, fonteTexto, FRACO, tr("Tempo no dia", "Time that day"));
        t.texto(770, 150, fonteTexto, FRACO, tr("Usuário", "User"));
        seguir(janela, pos, (int)v.size(), N_DIA);
        const int ini = janela;
        for (int i = ini; i < (int)v.size() && i < ini + N_DIA; i++) {
            const Sessao &s = j.sessoes[v[(size_t)i].sessao];
            int y = Y_DIA + (i - ini) * ALT;
            if (i == pos) t.cartao(ESQ - 16, y - 5, DIR - ESQ + 32, ALT, 10, LINHA);
            std::string quem;
            for (size_t u = 0; u < usuarios_.size(); u++)
                if (s.usuarios >> u & 1) quem += (quem.empty() ? "" : ", ") + nomeUsuario(u);
            t.texto(ESQ, y, fonteTexto, TEXTO, textoDiaHora(s.inicio));
            t.texto(300, y, fonteTexto, TEXTO, textoDiaHora(s.fim));
            t.direita(720, y, fonteTexto, TEXTO, textoDuracao(v[(size_t)i].segundos));
            t.texto(770, y, fonteTexto, quem.empty() ? FRACO : TEXTO, quem.empty() ? tr("sem usuário", "no user") : quem, DIR - 770);
        }
        definirLista(Y_DIA - 5, ALT, ini, std::min(N_DIA, (int)v.size() - ini), (int)v.size(), N_DIA);
        barraDeRolagem(t, Y_DIA - 5, N_DIA * ALT, ini, (int)v.size(), N_DIA);
        fecharQuadro(t, ajuda, 1);
        for (;;) {
            u64 b = esperarBotao();
            if (sair_) break;
            if (b & HidNpadButton_B) return;
            if (b & TOQUE) {
                const int p = pos, i = janela;
                tratarToque(b, pos, janela, (int)v.size(), N_DIA, false);
                if (pos != p || janela != i) break;
                continue;
            }
            if (mover(pos, (int)v.size(), N_DIA, b)) break;
        }
    }
}

enum Prazo { MEU, SETE, TRINTA, MES, ANO, TUDO, N_PRAZOS };

void limites(const Jogo &j, int prazo, int hoje, int &de, int &ate) {
    Data d = dataDe(hoje);
    de = ate = SEM_DIA;
    switch (prazo) {
        case MEU: de = j.marcaInicio; ate = j.marcaFim; break;
        case SETE: de = hoje - 6; ate = hoje; break;
        case TRINTA: de = hoje - 29; ate = hoje; break;
        case MES: de = diaDaData(d.ano, d.mes, 1); ate = hoje; break;
        case ANO: de = diaDaData(d.ano, 1, 1); ate = hoje; break;
        default: break;
    }
}

std::string faixa(int de, int ate) {
    if (de == SEM_DIA && ate == SEM_DIA) return tr("sem limite", "no limit");
    return (de == SEM_DIA ? std::string(tr("desde o começo", "from the start")) : tr("de ", "from ") + textoDia(de)) +
           (ate == SEM_DIA ? std::string(tr(" até agora", " until now")) : tr(" até ", " until ") + textoDia(ate));
}

void App::telaJogo(Jogo &j) {
    int pos = 0, janela = 0, prazo = j.temMarca() ? MEU : TUDO;
    const Imagem capa = reduzir(lerCapa(j.id), CAPA, CAPA);
    while (!sair_) {
        const char *const nomes[N_PRAZOS] = {tr("Período marcado", "Marked range"), tr("7 dias", "7 days"), tr("30 dias", "30 days"),
                                             tr("Este mês", "This month"), tr("Este ano", "This year"), tr("Tudo", "All")};
        const char *const ajuda[][2] = {{"A", tr("Sessões", "Sessions")}, {"X", tr("Começo", "Start")},
                                        {"Y", tr("Fim", "End")},          {"L/R", tr("Período", "Range")},
                                        {"ZL/ZR", tr("Usuário", "User")}, {"-", tr("Limpar período", "Clear range")},
                                        {"+", tr("Apagar horas", "Reset hours")}, {"B", tr("Voltar", "Back")}};
        int n = (int)j.dias.size(), de, ate;
        pos = std::max(0, std::min(pos, n - 1));
        seguir(janela, pos, n, N_DIAS);
        limites(j, prazo, hoje(), de, ate);
        Resumo r = j.resumo(de, ate, usuario_);

        Tela t = abrirQuadro(j.nome, nomeFiltro());
        const Resumo &g = j.total;
        desenharCapa(t, ESQ, 82, CAPA, j, capa);
        int y0 = 78;
        auto campo = [&](const char *rotulo, const std::string &valor, Cor c = TEXTO) {
            t.texto(276, y0, fonteTexto, FRACO, rotulo);
            t.texto(468, y0, fonteTexto, c, valor, DIR - 468);
            y0 += 27;
        };
        campo("TitleID", fmt("%016" PRIX64, j.id));
        campo(tr("Tempo total", "Total time"),
              textoDuracao(g.segundos) + "  (" + nSessoes(g.sessoes) + ", " + nDias(g.dias) + ")" +
                  (j.apagadas ? "  +  " + quantos(j.apagadas, "sessão apagada", "sessões apagadas", "reset session", "reset sessions")
                              : ""));
        campo(tr("Início do jogo", "First played"), g.sessoes ? textoDiaHora(g.primeira) : "-");
        campo(tr("Última vez", "Last played"), g.sessoes ? textoDiaHora(g.ultima) : "-");
        campo(tr("Período", "Range"), faixa(de, ate), FORTE);
        campo(tr("Tempo no período", "Time in range"),
              r.sessoes ? textoDuracao(r.segundos) + "  (" + nSessoes(r.sessoes) + ", " + nDias(r.dias) +
                              tr(", média de ", ", average ") + textoDuracao(r.segundos / r.dias) + tr(" por dia)", " per day)")
                        : tr("nada jogado", "nothing played"),
              FORTE);
        campo(tr("Início no período", "First in range"), r.sessoes ? textoDiaHora(r.primeira) : "-", FORTE);
        campo(tr("Última no período", "Last in range"), r.sessoes ? textoDiaHora(r.ultima) : "-", FORTE);

        constexpr int LA = (DIR - ESQ + 32) / N_PRAZOS;
        t.retangulo(ESQ - 16, 338, DIR - ESQ + 32, 2, LINHA);
        for (int i = 0; i < N_PRAZOS; i++) {
            int x = ESQ - 16 + i * LA;
            zona(x, 304, LA, 36, i);
            if (i == prazo) t.cartao(x, 304, LA, 36, 10, LINHA, false);
            t.texto(x + (LA - larguraTexto(fonteTexto, nomes[i])) / 2, 308, fonteTexto, i == prazo ? TEXTO : FRACO, nomes[i]);
        }
        t.texto(ESQ + 16, 344, fonteTexto, FRACO, tr("Dia", "Day"));
        t.direita(430, 344, fonteTexto, FRACO, tr("Tempo", "Time"));
        t.direita(590, 344, fonteTexto, FRACO, tr("Sessões", "Sessions"));
        std::string av = aviso();
        if (av.empty())
            t.direita(DIR, 344, fonteTexto, FRACO, fmt(tr("%d de %d", "%d of %d"), n ? pos + 1 : 0, n));
        else
            t.direita(DIR, 344, fonteTexto, ALERTA, av);

        const int ini = janela;
        int64_t maior = 1;
        for (const Dia &d : j.dias) maior = std::max(maior, d.segundos);
        for (int i = ini; i < n && i < ini + N_DIAS; i++) {
            const Dia &d = j.dias[(size_t)(n - 1 - i)];
            bool dentro = (de == SEM_DIA || d.dia >= de) && (ate == SEM_DIA || d.dia <= ate);
            int y = Y_DIAS + (i - ini) * ALT;
            if (i == pos) t.cartao(ESQ - 16, y - 5, DIR - ESQ + 32, ALT, 10, LINHA);
            if (dentro) t.cartao(ESQ - 4, y + 1, 6, ALT - 12, 3, FORTE);
            Cor c = dentro || i == pos ? TEXTO : FRACO;
            t.texto(ESQ + 16, y, fonteTexto, c, textoDia(d.dia) + "  " + diaDaSemana(d.dia));
            t.direita(430, y, fonteTexto, c, textoDuracao(d.segundos));
            t.direita(590, y, fonteTexto, c, fmt("%u", (unsigned)d.sessoes));
            constexpr int XB = 810, LB = DIR - XB;
            t.cartao(XB, y + 8, LB, 12, 6, i == pos ? TRILHO : BARRA);
            if (d.segundos > 0)
                t.cartao(XB, y + 8, std::max(12, (int)(LB * d.segundos / maior)), 12, 6, dentro ? FORTE : BOTAO);
            const char *m = d.dia == j.marcaInicio ? (d.dia == j.marcaFim ? tr("começo e fim", "start and end") : tr("começo", "start"))
                            : d.dia == j.marcaFim  ? tr("fim", "end")
                                                   : "";
            t.texto(650, y, fonteTexto, FORTE, m);
        }
        if (!n) t.texto(ESQ, Y_DIAS, fonteTexto, FRACO, tr("Este usuário não tem horas neste jogo.", "This user has no hours in this game."));
        definirLista(Y_DIAS - 5, ALT, ini, std::min(N_DIAS, n - ini), n, N_DIAS);
        barraDeRolagem(t, Y_DIAS - 5, N_DIAS * ALT, ini, n, N_DIAS);
        fecharQuadro(t, ajuda, 8);

        u64 b = esperarBotao();
        if ((b & TOQUE) && toque_ == Toque::Zona) {
            prazo = toqueValor_;
            b &= ~TOQUE;
        }
        b = tratarToque(b, pos, janela, n, N_DIAS, true);
        int dia = n ? j.dias[(size_t)(n - 1 - pos)].dia : SEM_DIA;
        if (b & HidNpadButton_B) return;
        if (trocarUsuario(b)) {
            pos = 0;
        } else if (b & HidNpadButton_A) {
            if (n) telaDia(j, dia);
        } else if (b & (HidNpadButton_X | HidNpadButton_Y)) {
            if (!n) continue;
            if (b & HidNpadButton_X) {
                j.marcaInicio = dia;
                if (j.marcaFim != SEM_DIA && j.marcaFim < dia) j.marcaFim = SEM_DIA;
            } else {
                j.marcaFim = dia;
                if (j.marcaInicio != SEM_DIA && j.marcaInicio > dia) j.marcaInicio = SEM_DIA;
            }
            prazo = MEU;
            j.atualizar(usuario_);
            salvar();
        } else if (b & HidNpadButton_Minus) {
            if (j.temMarca()) {
                j.marcaInicio = j.marcaFim = SEM_DIA;
                j.atualizar(usuario_);
                salvar();
            }
            prazo = TUDO;
        } else if (b & HidNpadButton_Plus) {
            if (menuApagar(j, dia)) {
                if (j.tudoApagado()) return;
                pos = 0;
                prazo = TUDO;
            }
        } else if (b & HidNpadButton_R) {
            prazo = (prazo + 1) % N_PRAZOS;
        } else if (b & HidNpadButton_L) {
            prazo = (prazo + N_PRAZOS - 1) % N_PRAZOS;
        } else {
            mover(pos, n, N_DIAS, b);
        }
    }
}

void App::telaLista() {
    int pos = 0, janela = 0;
    filtrar();
    while (!sair_) {
        const char *const criterios[] = {tr("jogado por último", "last played"), tr("mais tempo", "most time"), tr("nome", "name")};
        const char *const ajudaLista[][2] = {{"A", tr("Abrir", "Open")},        {"Y", tr("Apagar horas", "Reset hours")},
                                             {"X", tr("Ordem", "Sort")},        {"ZL/ZR", tr("Usuário", "User")},
                                             {"-", nomeVista(proxima(vista_))}, {"L/R", tr("Idioma", "Language")},
                                             {"+", tr("Sair", "Quit")}};
        const char *const ajudaLixeira[][2] = {{"A", tr("Restaurar", "Restore")},
                                               {"-", nomeVista(proxima(vista_))},
                                               {"L/R", tr("Idioma", "Language")},
                                               {"+", tr("Sair", "Quit")}};
        int n = (int)ordem_.size();
        pos = std::max(0, std::min(pos, n - 1));
        Tela t = abrirQuadro("SwitchLogger",
                             lixeira() ? "" : nomeFiltro() + "  •  " + tr("ordem: ", "sort: ") + criterios[criterio_]);
        std::string av = aviso();
        t.texto(ESQ, 80, fonteTexto, av.empty() ? FRACO : ALERTA, av.empty() ? std::string(nomeVista(vista_)) + ": " + nJogos(n) : av);
        if (!lixeira()) {
            t.direita(820, 80, fonteTexto, FRACO, "Total");
            t.direita(1010, 80, fonteTexto, FRACO, tr("Período marcado", "Marked range"));
            t.direita(DIR, 80, fonteTexto, FRACO, tr("Última vez", "Last played"));
        }
        seguir(janela, pos, n, N_LISTA);
        const int ini = janela;
        for (int i = ini; i < n && i < ini + N_LISTA; i++) {
            const Jogo &j = jogo((size_t)i);
            const int topo = Y_LISTA + (i - ini) * ALT_LISTA, y = topo + 12;
            if (i == pos) t.cartao(ESQ - 16, topo, DIR - ESQ + 32, ALT_LISTA, 10, LINHA);
            desenharCapa(t, ESQ - 8, topo + 3, MINI, j, minis_[ordem_[(size_t)i]].img);
            t.texto(ESQ + 56, y, fonteTexto, TEXTO, j.nome, 590);
            if (lixeira()) {
                t.direita(DIR, y, fonteTexto, TEXTO, nSessoes(j.apagadas));
                continue;
            }
            t.direita(820, y, fonteTexto, TEXTO, textoDuracao(j.total.segundos));
            if (j.temMarca()) t.direita(1010, y, fonteTexto, FORTE, textoDuracao(j.prazo.segundos));
            t.direita(DIR, y, fonteTexto, TEXTO, textoDia(diaDe(j.total.ultima)));
        }
        if (!n) t.texto(ESQ, Y_LISTA, fonteTexto, FRACO, tr("Nada aqui.", "Nothing here."));
        definirLista(Y_LISTA, ALT_LISTA, ini, std::min(N_LISTA, n - ini), n, N_LISTA);
        barraDeRolagem(t, Y_LISTA, N_LISTA * ALT_LISTA, ini, n, N_LISTA);
        if (lixeira())
            fecharQuadro(t, ajudaLixeira, 4);
        else
            fecharQuadro(t, ajudaLista, 7);

        auto carregar = [&](int i) {
            Mini &m = minis_[ordem_[(size_t)i]];
            if (m.tentou) return -1;
            m.tentou = true;
            m.img = reduzir(lerCapa(jogo((size_t)i).id), MINI, MINI);
            return m.img.vazia() ? 0 : 1;
        };
        u64 b = 0;
        bool nova = false;
        for (int i = ini; i < n && i < ini + N_LISTA && !b && !sair_; i++) {
            const int r = carregar(i);
            if (r < 0) continue;
            b = esperarBotao(true);
            if (r > 0) {
                nova = true;
                break;
            }
        }
        if (!b && nova) continue;
        for (int d = 0; d < 2 * N_LISTA && !b && !sair_; d++)
            for (int i : {ini + N_LISTA + d, ini - 1 - d}) {
                if (b || i < 0 || i >= n || carregar(i) < 0) continue;
                b = esperarBotao(true);
            }
        if (!b) b = esperarBotao();
        b = tratarToque(b, pos, janela, n, N_LISTA, true);
        if (b & HidNpadButton_Plus) return;
        if (b & HidNpadButton_Minus) {
            vista_ = proxima(vista_);
            pos = 0;
            ordenar();
        } else if (b & (HidNpadButton_L | HidNpadButton_R)) {
            idiomaAtual = idiomaAtual == Idioma::PT ? Idioma::EN : Idioma::PT;
            if (!arquivos_.salvarIdioma(idiomaAtual)) erroAoSalvar_ = true;
        } else if (b & (HidNpadButton_A | HidNpadButton_Y)) {
            if (!n) continue;
            if (lixeira() || (b & HidNpadButton_Y))
                menuApagar(jogo((size_t)pos), SEM_DIA);
            else
                telaJogo(jogo((size_t)pos));
            ordenar();
        } else if (lixeira()) {
            mover(pos, n, N_LISTA, b);
        } else if (trocarUsuario(b)) {
            pos = 0;
        } else if (b & HidNpadButton_X) {
            criterio_ = (criterio_ + 1) % 3;
            pos = 0;
            ordenar();
        } else {
            mover(pos, n, N_LISTA, b);
        }
    }
}

void App::telaErro(const std::string &a, const std::string &b) {
    const char *const ajuda[][2] = {{"+", tr("Sair", "Quit")}};
    Tela t = abrirQuadro("SwitchLogger", "");
    t.texto(ESQ, 100, fonteTexto, ALERTA, a);
    t.texto(ESQ, 140, fonteTexto, TEXTO, b);
    fecharQuadro(t, ajuda, 1);
    while (!sair_ && !(esperarBotao() & HidNpadButton_Plus)) {}
}

int App::rodar() {
    idiomaAtual = idiomaDoConsole();
    Idioma escolhido = idiomaAtual;
    if (arquivos_.lerIdioma(escolhido)) idiomaAtual = escolhido;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad_);
    hidInitializeTouchScreen();
    if (R_FAILED(framebufferCreate(&fb_, nwindowGetDefault(), Tela::L, Tela::A, PIXEL_FORMAT_RGBA_8888, 2))) return 1;
    if (R_FAILED(framebufferMakeLinear(&fb_))) {
        framebufferClose(&fb_);
        return 1;
    }
    progresso(tr("Lendo o registro do console...", "Reading the console's play log..."), 0, 1);
    Result rc = carregar();
    if (R_FAILED(rc)) {
        telaErro(fmt(tr("Não consegui ler o registro de jogo (erro 0x%x).", "Could not read the play log (error 0x%x)."), (unsigned)rc),
                 tr("Nada foi alterado. Anote o código do erro.", "Nothing was changed. Note the error code."));
    } else if (jogos_.empty()) {
        telaErro(tr("Nenhum jogo encontrado no registro.", "No games found in the log."), "");
    } else {
        mkdir(RAIZ, 0777);
        arquivos_.lerMarcas(jogos_);
        minis_.resize(jogos_.size());
        dados_.reset(static_cast<NsApplicationControlData *>(malloc(sizeof(NsApplicationControlData))));
        ns_ = dados_ && R_SUCCEEDED(nsInitialize());
        buscarNomes();
        telaLista();
        if (ns_) nsExit();
    }
    framebufferClose(&fb_);
    return 0;
}

}

int main(int, char **) {
    App app;
    return app.rodar();
}
