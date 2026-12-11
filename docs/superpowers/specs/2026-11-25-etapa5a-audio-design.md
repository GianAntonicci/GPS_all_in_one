# Design — Etapa 5a: áudio (tons por I2S)

Data: 2026-11-25 · Complementa `2026-11-25-dispositivo-gps-lora-design.md` e `2026-11-25-etapa3-ui-design.md`

A etapa 5 foi dividida em três partes independentes, feitas nesta ordem: **5a áudio**, 5b IMU e 5c scanner CC1101.

## Intenção

Fornecer retorno sonoro limpo e sem estalos via I2S para interações do encoder e recebimento de mensagens, respeitando sempre o volume configurado pelo usuário.

## Decisões do usuário

| Tema | Decisão |
|---|---|
| Volume | Todos os sons seguem o volume configurado na NVS (`0` = mudo) |
| Sons | Bipe de clique (`Click`), confirmação de toque longo (`Hold`) e notificação de mensagem recebida (`Message`) |
| Abordagem | **Task de áudio dedicada**, dona do I2S, com fila de pedidos e sequenciador de padrões puro, testado no host |

## Decisões de implementação

- Girar o encoder **não** faz som. O clique dá um "tic" curto e o `Hold2s` (volta ao menu principal) dá um bipe de confirmação.

## Abordagens consideradas

- **A. Task de áudio dedicada (escolhida).** Recebe "tocar padrão X" ou "parar" por uma fila e alimenta o I2S. A UI nunca bloqueia.
- **B. Gerar as amostras na task de UI.** Rejeitada: `i2s_write` bloqueia quando o buffer enche, o que trava o encoder e a tela. Se a UI atrasa, o som sai picotado.
- **C. Tocar WAV do SD.** Rejeitada: dependeria do cartão, e a spec pede tons gerados.

## Padrões

Os valores são iniciais e ajustáveis em constantes. A prioridade vai de 1 (maior) a 2.

| Padrão | Tons | Repete | Nível | Prioridade |
|---|---|---|---|---|
| `Message` | 1000 Hz 100 ms, pausa 60, 1500 Hz 100 ms | não | volume | 1 |
| `Hold` | 1500 Hz 80 ms | não | volume | 2 |
| `Click` | 2000 Hz 15 ms | não | volume | 2 |

- **Precedência:**
  - Um pedido de prioridade menor (número maior) que o padrão tocando é ignorado (clique não interrompe mensagem).
  - Um pedido de prioridade igual ou maior substitui o atual (mensagem interrompe clique).

## Lógica pura (`lib/audio/`, testada no host)

- **`ToneSequencer`:**
  - `play(Pattern, now)` e `stop(Pattern)`.
  - `current(now)` retorna `{freqHz}` ou silêncio.
  - `playing()` diz o que está ativo.
  - Aplica a precedência acima.
- **`toneAmplitude(volumePct)`:**
  - Curva perceptual quadrática (`0..26000`).
  - Volume 0 → 0.
- **`AudioCues`:**
  - `forGesture(Gesture)`: mapeia `Click` → `Pattern::Click`, `Hold2s` → `Pattern::Hold`, `None` → `Pattern::None`.
  - `forMessage()`: retorna `Pattern::Message`.

## Glue (`src/audio`)

- **Task `audio`:** core 1, prioridade 3 (acima da UI, para não faltar amostra), stack 4096.
- **I2S legado** (`driver/i2s.h`):
  - 16 kHz, 16 bit, stereo com o mesmo valor nos dois canais (o MAX98357A mistura L+R);
  - pinos BCLK 15, LRC 16, DIN 17;
  - DMA de 4 × 256 frames.
- Gera seno por tabela, com rampa de ~3 ms no início e no fim de cada tom para não estalar.
- **Ocioso:** zera o DMA, chama `i2s_stop` e dorme em `xQueueReceive(..., portMAX_DELAY)`. Sem BCLK, o MAX98357A entra em shutdown e gasta menos. Ao chegar um pedido, `i2s_start`.
- **API thread-safe** (fila de 8):
  - `audioBegin(volumePct)`;
  - `audioPlay(Pattern)`;
  - `audioStop(Pattern)`;
  - `audioSetVolume(pct)`.
- Ao mudar o volume em Configurações, toca um `Click` no novo volume, como prévia.

## Testes

- **Host:**
  - sequência de tons e tempos de cada padrão;
  - precedência (clique não interrompe mensagem; mensagem interrompe clique);
  - curva de amplitude com volume 0, 50, 100 e clamp > 100;
  - `AudioCues`: gestos (`Click`, `Hold2s`, `None`) e `Message`.
- **Firmware:** `pio run -e esp32s3` compila.
- **Hardware (depois):** ouvir cada padrão; volume 0 silencia todos os sons; sem estalos.
