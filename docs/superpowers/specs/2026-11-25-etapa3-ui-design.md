# Design — Etapa 3: UI, encoder, OLED e SPI compartilhado

Data: 2026-11-25 · Complementa `2026-11-25-dispositivo-gps-lora-design.md`

## Intenção

Dar ao dispositivo GPS + LoRa uma interface clara e direta: tela legível, poucos gestos, retorno rápido ao menu principal com toque longo (≥ 2 s) em qualquer tela e o estado do enlace sempre visível no OLED. Até agora tudo era operado pelo console serial. Esta etapa substitui esse uso; o console continua só para debug.

## Objetivos

- Menu raiz e as telas Amigo, Mensagens (com mensagens rápidas, teclado e histórico), GPS e Configurações.
- OLED de status sempre ligado.
- Economia de energia: TFT apagado após 30 s.
- Mutex do SPI pronto para o SD (etapa 4) e para o CC1101 (etapa 5).

## Não-objetivos (ficam para outras etapas)

- Mapa e Scanner: nesta etapa são telas "em breve".
- Áudio: bipes de clique e mensagem ficam para a etapa 5.
- Acordar por movimento (IMU) fica para a etapa 5.
- GPX fica para a etapa 4.

## Anti-objetivos

- Cliques acidentais com a tela apagada no bolso.
- A tela piscar ou deixar resto de tela antiga.
- A UI atrasar o rádio. A UI nunca bloqueia a task de rádio, e o SPI nunca é segurado por mais de um quadro.

## Decisões do usuário

| Tema | Decisão |
|---|---|
| Voltar | item **"← Voltar"** no topo de cada tela interna; no menu raiz não há Voltar |
| Orientação | TFT em **retrato 240×320** (`TFT_ROTATION=0` padrão; `2` se invertido) |
| Barra de status | **não existe no TFT**; hora, bateria, satélites e sinal ficam no OLED |
| Estilo | **escuro**; menu raiz em **lista vertical** de 6 itens grandes com ícones à esquerda; o selecionado fica em amarelo (#FFD400) sobre azul-escuro (#243040); fundo #101418 |
| OLED | linha 1: `HH:MM  ⌖sats  bat%`; linha 2: `ID barras idade ✉` (ou `LORA ERRO` / `ID REPETIDO`) |
| Teclado | **grade 7×7**: A–Z, 0–9 e `. , ? !` em 6 linhas, mais ⌫, espaço, ABC/abc e ENVIAR; o giro percorre as teclas linha por linha |
| Mensagens rápidas | "Estou bem", "Preciso de ajuda", "Onde voce esta?", "Venha ate mim", "Ok", "Ferido" |
| Toque longo (≥ 2 s) | Em qualquer tela (com TFT aceso), volta imediatamente para o menu principal |
| Abordagem gráfica | **quadro inteiro em PSRAM** (sprite 240×320×16 bit), enviado inteiro ao TFT |

Os mockups aprovados estão em `.superpowers/brainstorm/` (não versionado): `estilo-telas-paisagem.html` (opção C) e `teclado.html` (opção A).

## Abordagens consideradas

- **A. Desenho parcial direto no TFT.** Rejeitada: pisca e obriga cada tela a controlar o que já está desenhado.
- **B. LVGL.** Rejeitada: pesada, fora da lista de bibliotecas, com estilo próprio difícil de adaptar ao visual aprovado, e complica o mapa de tiles.
- **C. Quadro inteiro em PSRAM (escolhida).** Não pisca e cada tela só desenha o seu estado atual. O mapa da etapa 4 desenha no mesmo quadro. Custa cerca de 30 ms de SPI por quadro, o que é irrelevante a poucos quadros por segundo.

## Arquitetura

### Tasks

| Task | Core | Função |
|---|---|---|
| radio | 0 | já existe (LoRa, GPS, bateria) |
| ui | 1 | entrada do encoder, telas, quadro do TFT, OLED, consumo dos `RadioEvt` |
| loop() | 1 | só o console de debug (`consolePoll`) |

A UI passa a ser a **única consumidora** de `radioNextEvent`. Quando `DEBUG_LOG` está ligado, ela repassa cada evento ao console para impressão (`consolePrintEvent`).

### Novos eventos do rádio

A UI precisa saber qual seq corresponde à mensagem que ela pediu para enviar. A task de rádio passa a publicar:

- `MsgQueued{seq, text}` quando `sendMsg` aceita;
- `MsgBusy` quando já há uma MSG ou PING pendente.

A entrega continua chegando por `Delivery{seq, Delivered/Failed}`.

### SPI compartilhado

`src/spi_bus.h`: `spiLock()` e `spiUnlock()` com mutex FreeRTOS. Todo acesso de TFT, SD e CC1101 acontece entre os dois. O TFT_eSPI usa o barramento FSPI nos pinos do spec. Cada `pushSprite` é uma seção crítica.

### Quadro e backlight

- `TFT_eSprite` de 240×320 em 16 bit, alocado em PSRAM, com `setRotation(TFT_ROTATION)` no TFT (`0` padrão retrato, `2` invertido).
- **Redesenho:**
  - sob demanda: entrada, evento ou mudança de estado relevante;
  - 1× por segundo enquanto a tela mostrada tiver relógio ou idades.
  - Máximo de 20 quadros por segundo.
- **Backlight / Energia (`TFT_HAS_BL`):**
  - `TFT_HAS_BL=0` (padrão — TFT 2,0" ST7789 sem pino BL, backlight direto no VCC, RST no RST/EN): não configura LEDC nem usa o GPIO 14. Ao apagar (30 s), envia `DISPOFF` (`0x28`) + `SLPIN` (`0x10`) sob `spiLock()`; ao acordar, envia `SLPOUT` (`0x11`), aguarda 120 ms sem bloquear a `uiTask` e envia `DISPON` (`0x29`). O item **Brilho** fica oculto em Configurações (preservando o valor da NVS).
  - `TFT_HAS_BL=1`: PWM LEDC no GPIO 14. O brilho vem das Configurações (10–100%, passos de 10); ao apagar vai a 0.
- **Tela apagada:** após 30 s sem entrada (exceto durante calibração da bússola), a tela apaga e o redesenho para.
- **Acordar a tela:**
  - A primeira entrada (giro, clique ou toque longo) com a tela apagada **só acorda**: não navega e não executa ação.
  - Mensagem recebida ou movimento detectado pelo IMU (WoM) também acendem a tela.

### Fontes e texto

As fontes nativas do TFT_eSPI (GLCD, Font2 e Font4, com setTextSize) são **ASCII**. Os rótulos da UI ficam **sem acento** ("Configuracoes", "Posicao"), coerentes com as mensagens, que já são ASCII. Os ícones (seta, envelope, satélite, barras) são desenhados com primitivas.

### Encoder

**Pinos:** A=4, B=5 e SW=6, todos `INPUT_PULLUP`.

**Giro:**
- ISR por mudança em A e B, com tabela de estados de quadratura (rejeita transições inválidas e bounce).
- `ENC_STEPS_PER_DETENT = 4` (constante, ajustável no hardware). A ISR acumula passos num contador atômico.
- A UI converte passos em "cliques de giro", ±1 por detent.

**Botão:**
- ISR registra a mudança. A máquina de gestos roda na task de UI a cada 5 ms, com debounce de 30 ms.
- Gestos:

| Gesto | Quando dispara |
|---|---|
| `Click` | botão solto antes de 2 s |
| `Hold2s` | **quando completa 2 s ainda pressionado** (não espera soltar): volta ao menu principal |

- Depois de um Hold, soltar não gera Click.

### Navegação

- **Menu raiz:** lista vertical na ordem Amigo, Mensagens, Mapa, GPS, Scanner, Configuracoes. O giro percorre os itens e dá a volta.
- **Telas internas:** são listas de itens selecionáveis, sendo o item 0 sempre "← Voltar".
- **Telas sem outro item** (Amigo, GPS, placeholders): o cursor fica parado no Voltar e qualquer clique volta.
- **Pilha de telas:** profundidade máxima de 3, por exemplo Menu → Mensagens → Teclado.
- **Banner:** banner de mensagem recebida fica por cima da pilha.

### Telas

- **Amigo:**
  - em cima, seta grande centralizada para `relativeBearingDeg(bearing, meuRumo)`, com "+38 deg do rumo" embaixo e distância em destaque;
  - **rumo antigo (parado sem bússola calibrada): a seta continua relativa ao último rumo**, com o aviso "rumo antigo - ande";
  - sem nenhum rumo conhecido (nunca andou desde o 1º boot e sem bússola calibrada), a seta aponta para o norte absoluto, com o texto "N^ (sem rumo)";
  - embaixo, sinal em dBm com barras, "Ult. msg: ha 25 s", "Posicao: ha 31 s" e a bateria do amigo;
  - sem posição do amigo: "Sem posicao do amigo"; sem a minha: "Sem minha posicao".
- **Mensagens:**
  - itens: "Escrever mensagem…", as 6 rápidas e o histórico, que é rolável e mostra as mais novas primeiro;
  - o histórico guarda as **últimas 20 mensagens em RAM**: enviadas (✓ entregue, ✗ falhou, … pendente) e recebidas, com o horário local;
  - clicar numa rápida envia na hora. Com uma mensagem pendente aparece "Aguarde…" e nada é enviado.
  - Cada mensagem do histórico ocupa uma linha, cortada com "…" se não couber. *(Decisão do builder.)*
  - Clicar numa mensagem abre o **Detalhe**: texto inteiro em várias linhas, remetente, hora e estado. Uma mensagem minha que falhou ganha o item "Reenviar". A pilha fica em Menu → Mensagens → Detalhe, profundidade 3.
- **Teclado:**
  - linha de texto com contador `n/48`;
  - grade 7×7 (adaptada a 240 px de largura): `ABCDEFG`, `HIJKLMN`, `OPQRSTU`, `VWXYZ01`, `2345678`, `9.,?!` + ⌫ (2 colunas), e última linha com espaço (2), ABC/abc (2) e ENVIAR (3);
  - o giro dá a volta na grade. ENVIAR com o texto vazio não faz nada.
  - Depois de enviar, volta para Mensagens.
- **GPS:** lista vertical com Fix/satélites/HDOP, lat/lon (posição atual ou "ultima posicao"), altitude baro/GPS, velocidade, rumo, temperatura/umidade, pressão + seta de tendência, data/hora local + fonte da hora (`GPS`/`RTC`), bateria e status da trilha GPX.
- **Configuracoes:**
  - **ID:** edita 2 caracteres [A-Z0-9]. Clicar entra no modo de edição do 1º caractere, girar troca, clicar passa ao 2º e clicar de novo confirma.
    - **Salvar um ID novo reinicia o aparelho** (`ESP.restart()` após "Reiniciando…"), porque o Link guarda o ID no boot.
  - **Brilho** (exibido apenas com `TFT_HAS_BL=1`) e **Volume:** clicar entra no modo de edição, girar ajusta em passos de 10 e clicar salva na NVS. O brilho tem efeito imediato.
  - **Canal:** só leitura ("921,15 MHz (fixo)").
  - Se houver conflito de ID detectado: aviso em vermelho "ID repetido! Mude o ID".
- **Mapa e Scanner:** "Em breve (etapa 4)" e "Em breve (etapa 5)", com Voltar.

### Dados novos no estado

*(Decisões do builder.)*
- `SharedState.peerId[3]`: o ID do amigo, preenchido com qualquer pacote válido recebido. Usado no banner e no histórico.
- Brilho: a NVS continua guardando 0–255 (`bri`). A UI converte para 10–100% (passos de 10) e de volta; um valor antigo é arredondado para o passo mais próximo.

### Banner de mensagem recebida

- Mostra "B2: texto" numa faixa de 40 px no topo durante 5 s, por cima da tela atual.
- O ícone ✉ fica ativo no OLED até a tela Mensagens ser aberta.

### OLED (SSD1306 128×32, I2C 0x3C, SDA 8 / SCL 18, 400 kHz)

- Atualiza 2× por segundo, a partir da task de UI.
- **Linha 1:**
  - `HH:MM`, ou `--:--` sem hora;
  - ícone de satélite e o número de satélites;
  - `NN%` da bateria, piscando quando estiver baixa.
- **Linha 2:**
  - o meu ID;
  - barras de sinal: 4 a partir de −90 dBm, 3 a partir de −100, 2 a partir de −110, 1 a partir de −120, senão 0; `----` sem contato;
  - idade do último pacote do amigo: `25s`, `12m`, `3h` ou `--`;
  - `✉` piscando quando há mensagem nova.
- Prioridade da linha 2, da maior para a menor:
  1. `LORA ERRO` (`loraOk == false`)
  2. `ID REPETIDO` (`idConflict`)
  3. linha normal
- Quando o IMU entrar no I2C (etapa 5), o I2C ganha um mutex. Nesta etapa só a UI usa o barramento.

## Lógica pura (testada no PC, em `lib/ui_logic`)

- Decodificação de quadratura (tabela) e acumulação por detent.
- Máquina de gestos do botão: debounce, Click e Hold2s.
- Navegação em grade com volta e em listas com Voltar.
- Modelo do teclado: cursor, inserir, ⌫, maiúsculas, limite de 48 e posição de cada tecla.
- Histórico de 20 mensagens com estados (pendente, entregue, falhou) casados por seq.
- Formatação: distância, idades ("ha 25 s", "12m"), barras de sinal e as linhas do OLED.
- Política de energia e acordar (`DisplayPower` + `WakePolicy`): a primeira entrada com a tela apagada apenas acorda o display.

## Deixado ao builder

- Tamanhos exatos de fonte e espaçamentos (seguindo os mockups).
- Desenho dos ícones.
- Valor final de `ENC_STEPS_PER_DETENT`, ajustado no hardware.
- Estrutura interna das classes de tela.
