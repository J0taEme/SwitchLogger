<p align="center"><img src="icon.jpg" width="128" alt="Ícone: um diário amarelo com um relógio na capa"></p>

# SwitchLogger

🇧🇷 Português · 🇬🇧 [English](README.en.md)

Programa (homebrew, `.nro`) para Nintendo Switch que mostra **em que dias e por quantas horas** você jogou cada jogo.

> ⚠️ Feito com inteligência artificial (Claude, da Anthropic) e testado pelo autor em um Switch em modo portátil. Sem garantia para outros consoles. Use por sua conta e risco.

| Lista | Jogo |
|---|---|
| ![Lista de jogos](imagens/lista.png) | ![Tela de um jogo](imagens/jogo.png) |

<sub>Telas de demonstração, com jogos inventados.</sub>

## O que faz
- Tempo total, primeira e última vez de cada jogo; horas por dia e cada sessão.
- Períodos: 7 dias, 30 dias, mês, ano ou o **período marcado**: na tela do jogo, escolha um dia e aperte **X** para o começo e **Y** para o fim (**-** limpa).
- Filtro por usuário (**ZL/ZR**).
- Três listas, que o **-** alterna: **Instalados**, **Não instalados** (jogos desinstalados que estão no histórico) e **Apagados**.
- **"Apagar horas" só dentro do app:** o jogo some da lista e, quando você jogar de novo, volta contando só a data e o tempo novos. Dá para restaurar.
- Touch (linhas, abas, ícones do rodapé, rolagem) e idioma em português ou inglês: segue o console (português do Brasil ou de Portugal fica em português, o resto em inglês). **L/R** na lista troca, e a escolha fica guardada.

## Segurança
- **Só lê** o histórico de jogo do console. Não escreve nele, nos saves, na NAND nem em configurações. Não usa internet.
- Só grava na própria pasta, `sd:/config/switchlogger/`. O "apagar" é uma anotação do app: o histórico real do console continua intacto.
- `teste/seguranca.py` falha se o código ganhar qualquer chamada que possa alterar o console, e roda a cada compilação no GitHub.

## Instalar
1. Copie o `switchlogger.nro` (aba *Releases*) para `sd:/switch/`.
2. Abra pelo hbmenu, de preferência **pelo Álbum**: abrir segurando R em cima de um jogo faz o console contar esse tempo como do jogo.

O app cria `sd:/config/switchlogger/` com `marcas.txt` (períodos e o que foi apagado), `idioma.txt`, `capas/` (cópia das capas, para continuarem aparecendo após desinstalar) e `nomes.txt` (nomes dos jogos; para corrigir um, edite a linha ou acrescente `TITLEID Nome`). Para desinstalar, apague o `.nro` e essa pasta.

## Como o tempo é contado
- **Sessão:** de abrir o jogo até fechá-lo. Vale, com o tempo inteiro, para todos os usuários que entraram nela.
- **Só conta em primeiro plano.** Menu HOME, outro programa ou tela bloqueada pausam o relógio. Mudar a data ou a hora do console não altera a duração.
- **Sessão que passa da meia-noite:** o tempo se divide entre os dias, mas ela conta uma vez só no total.
- **Precisão:** só horas e minutos, sem os segundos. Pode aparecer 1 minuto a menos que um cronômetro.
- **Limites:** o console guarda um histórico limitado, e jogo aberto agora conta até o último evento anotado.

## Compilar
Precisa do [devkitPro](https://devkitpro.org) (ou Docker):
```
python ferramentas/gerar_titulos.py     # opcional: nomes de jogos desinstalados
docker run --rm -v "${PWD}:/app" -w /app devkitpro/devkita64 make
```
Testes no PC (g++ e Pillow): `python teste/seguranca.py`, `python teste/uso.py` e `python teste/jpeg.py`. As imagens acima são refeitas por `python ferramentas/gerar_imagens.py`.

## Créditos
- **Ideia, requisitos e testes:** J0taEme. **Código, testes e documentação:** Claude, da Anthropic (IA).
- [libnx](https://github.com/switchbrew/libnx) e [devkitPro](https://devkitpro.org).
- [Roboto](https://fonts.google.com/specimen/Roboto), fonte embutida, SIL OFL 1.1 (`LICENCA-FONTE.txt`).
- Ícones dos botões: [Free Controller & Key Prompts](https://thoseawesomeguys.com/prompts/), de Nicolae "Xelu" Berbece (Those Awesome Guys), CC0, recoloridos com a paleta do app (`LICENCA-ICONES.txt`).
- Paleta [Sweetie 16](https://lospec.com/palette-list/sweetie-16), de GrafxKid.
- [titledb](https://github.com/blawar/titledb), só no script opcional de nomes.
- [NX-Activity-Log](https://github.com/tallbl0nde/NX-Activity-Log) e [LibHac](https://github.com/Thealexbarney/LibHac): consultados para entender o formato do histórico. Nenhum código de terceiros foi copiado.

Licença MIT (`LICENSE`). Projeto independente, sem ligação com a Nintendo.
