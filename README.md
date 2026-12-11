# Dispositivo GPS + Mapa Offline + Comunicador LoRa (ESP32-S3)

Firmware completo em **PlatformIO (Arduino / FreeRTOS)** para um par de dispositivos portáteis idênticos ("tudo em um") que combinam **GPS, mapa offline e comunicador LoRa**: ficam guardados desligados (consumo zero via chave física na bateria) e, quando ligados, trocam posição automática e mensagens curtas via LoRa com alcance máximo, além de oferecer mapa offline, bússola/seta até o amigo, gravação de trilha GPX, barômetro/clima e scanner RF somente-RX.

---

## Funcionalidades

- **Comunicação LoRa de longo alcance (DX-LR22 / LLCC68):**
  - Configurado automaticamente pelo firmware a cada boot (`AT+LEVEL0` — SF11, BW 125 kHz, CR 4/8, 22 dBm, canal fixo de fábrica `0x47` = **921,15 MHz**, RSSI anexado).
  - Protocolo ASCII compacto com checksum XOR (`$TIPO,ID,SEQ,...*CK\n`), deduplicação, ACK e reenvio automático (`MSG`, `POS`, `PING`, `ACK`). Pacotes desconhecidos são ignorados sem travar e registrados como aviso.
  - Posição automática (`POS`) a cada 30 s quando há fix GPS.
- **Interface e Navegação (TFT 2,0" ST7789 retrato 240×320 + OLED 128×32 + Encoder):**
  - **Menu:** lista vertical de 6 itens grandes com ícones à esquerda.
  - **Amigo:** seta direcional grande centralizada em cima (usa `gps.course` em movimento ≥ 1,5 km/h e bússola calibrada parado/sem fix, sem aviso de "rumo antigo"; mantém fallback com "rumo antigo" se a bússola não estiver calibrada), distância em destaque, RSSI com barras, idades de contato/posição e bateria do amigo embaixo.
  - **Mensagens:** 6 mensagens rápidas pré-definidas, teclado na tela em grade **7×7** adaptado a 240 px de largura e histórico vertical rolável (9 linhas visíveis) com status de entrega (pendente / entregue / falhou + reenvio).
  - **Mapa offline:** tiles 256×256 do cartão microSD (`/tiles/{z}/{x}/{y}.jpg`) centrados em **240×320** com cache LRU em PSRAM (~24 tiles), sua posição (seta orientada pelo rumo unificado), posição do amigo (ou seta na borda se fora da tela), linha da trilha da sessão e zoom pelo encoder.
  - **GPS:** lista vertical com Fix/satélites/HDOP, coordenadas, altitude barométrica calibrada pelo GPS (com fallback para altitude GPS), velocidade, rumo, temperatura, umidade, pressão com seta de tendência (`↑ / → / ↓`) e alerta de queda rápida (`> 2 hPa` em 3 h), data/hora local (UTC-3) com **fonte da hora (`GPS`/`RTC`)**, bateria e estado da gravação GPX.
  - **Scanner CC1101 (somente RX):** espectro horizontal de 60 barras (`4 px` por barra = 240 px) + peak-hold nas faixas **433**, **868** e **915 MHz** (abre por padrão na faixa de `CC1101_BAND_MHZ`, padrão `433` para o E07-M1101D 433 MHz, exibindo aviso discreto nas demais faixas); entra em sleep (`SIDLE` + `SPWD`) fora da tela.
  - **Configurações:** lista vertical com ID do aparelho (2 caracteres), brilho do TFT (exibido apenas com `TFT_HAS_BL=1`), volume, declinação magnética (padrão `-21,5°` para São Paulo), modo **Calibrar bússola** (girar em 8 por ~20 s) e **Orientação da IMU** (preset manual entre 24 rotações ou modo assistido em 2 passos), salvos na NVS; canal LoRa exibido apenas para leitura.
  - **OLED sempre ligado:** hora local (disponível já no boot via RTC DS3231), bateria %, satélites, barra de sinal/idade do amigo, ícone de mensagem nova e avisos de enlace (`LORA ERRO`, `ID REPETIDO`).
  - **Economia de energia:** TFT apaga após 30 s sem interação (`DISPOFF` + `SLPIN` com `TFT_HAS_BL=0`, ou PWM 0 no GPIO 14 com `TFT_HAS_BL=1`) e acorda por encoder, movimento (IMU) ou mensagem recebida.
- **Relógio em Tempo Real (RTC DS3231 mini, sem EEPROM):** mantém a hora em UTC mesmo com o aparelho desligado (`0x68`). No boot, fornece hora imediata para OLED, UI e nomes de arquivo GPX antes do fix GPS; quando há fix GPS válido, sincroniza automaticamente no máximo 1×/hora ou se a diferença ultrapassar 2 s. Fonte de hora centralizada com prioridade **GPS > RTC > inválida** (se ausente ou sem bateria, o aparelho funciona normalmente aguardando o GPS).
- **Trilha GPX (`/tracks/AAAAMMDD_HHMMSS.gpx`):** grava ponto a cada 10 s ou 20 m com flush e fechamento válido de XML a cada ponto (resiste a corte abrupto de energia).
- **Áudio I2S (MAX98357A):** tons gerados em software com rampa anti-estalo para clique, toque longo e mensagem recebida; todos os sons respeitam o volume configurado (`0` = mudo).
- **IMU 9DoF (ICM-20948) + Barômetro (BME280):** autodetecção I2C com scan no boot (cada sensor ausente é tolerado e exibe `"--"`). O ICM-20948 acorda o TFT por movimento (WoM no GPIO 7) e fornece bússola com compensação de inclinação (AK09916). O BME280 mede temperatura, umidade, pressão (tendência de 3 h) e altitude barométrica a cada 5 s.
- **Monitoramento de bateria:** leitura via ADC1 (divisor 100k/100k), média móvel, curva Li-ion 1S e aviso abaixo de 15%.

---

## Hardware Necessário

| Componente | Modelo / Especificação |
|---|---|
| MCU | **ESP32-S3-DevKitC-1 N16R8** (16 MB Flash QIO, 8 MB PSRAM OPI) |
| Display principal | TFT 2,0" **ST7789** 240×320 SPI sem touch e **sem pino BL** (somente CS, DC, RST, SDA, SCL, VCC, GND; backlight ligado direto no VCC) |
| Display de status | OLED **SSD1306** 128×32 I2C (`0x3C`) |
| Rádio LoRa | **DX-LR22-900T22D** (UART transparente, 915 MHz, 22 dBm) |
| GPS | **NEO-6M** (UART 9600 bps) |
| IMU / Bússola | **ICM-20948** 9DoF I2C (`0x69` com `AD0` em `3V3` quando o RTC DS3231 está presente; ou `0x68` sem RTC) com pino INT |
| RTC | **DS3231 mini** (sem EEPROM) I2C (`0x68` fixo) com bateria backup |
| Barômetro / Clima | **BME280** I2C (`0x76` ou `0x77`, autodetectado) |
| Áudio | Amplificador I2S **MAX98357A** + alto-falante (pino `SD` ligado a `VIN`) |
| Scanner RF | **CC1101 Ebyte E07-M1101D V2.0 (433 MHz)** + adaptador **HW-200** alimentado em **3,3 V** (o regulador AMS1117 do adaptador precisa de 5 V; em 3,3 V o pino VCC passa direto e funciona; somente RX) |
| Armazenamento | Leitor **microSD** SPI (cartão formatado em FAT32) |
| Entrada | **Encoder rotativo** com botão (A / B / SW) |
| Alimentação | Bateria Li-ion 1S + **chave física** de corte + **boost 5 V** para o DX-LR22 + divisor resistivo **100k/100k** no ADC |

> **Atenção na alimentação do LoRa:** o DX-LR22 aceita 3,3–5,5 V, mas **≥ 5 V é necessário para atingir os 22 dBm** reais. Com bateria Li-ion 1S, use um regulador boost de 5 V e capacitores de **100 µF + 0,1 µF** junto ao VCC do módulo.

### Pinagem (ESP32-S3)

Definida em [src/config.h](src/config.h):

| Função | GPIO | Observações |
|---|---|---|
| SPI `SCK` / `MOSI` / `MISO` | `12` / `11` / `13` | Barramento FSPI compartilhado (TFT, SD, CC1101) |
| TFT `CS` / `DC` / `BL` | `10` / `9` / `14` *(livre se `TFT_HAS_BL=0`)* | `TFT_RST` ligado ao `RST/EN` da placa (`TFT_RST=-1`); com `TFT_HAS_BL=0` (padrão) o GPIO `14` fica livre e o display usa `DISPOFF`/`SLPIN` |
| microSD `CS` | `21` | Compartilha FSPI sob mutex `spiLock()` |
| CC1101 `CSN` | `47` | Compartilha FSPI via adaptador HW-200; somente RX (`CE`/`IRQ` sem ligação) |
| I2C `SDA` / `SCL` | `8` / `18` | Compartilhado (OLED `0x3C`, DS3231 `0x68`, ICM-20948 `0x69` c/ `AD0=3V3`, BME280 `0x76/0x77`) sob `i2cLock()` |
| ICM-20948 `INT` | `7` | Interrupção Wake-on-Motion (ativo alto, latched) |
| GPS `RX` / `TX` (lado ESP) | `44` / `43` | `Serial1`, 9600 bps |
| LoRa `RX` / `TX` (lado ESP) | `40` / `39` | `Serial2`, 9600 bps |
| LoRa `M0` / `M1` / `AUX` | `41` / `42` / `2` | `M0`/`M1` sempre `INPUT_PULLDOWN`; `AUX` alto = ocupado |
| I2S `BCLK` / `LRC` / `DIN` | `15` / `16` / `17` | 16 kHz, 16-bit estéreo (MAX98357A mistura L+R) |
| Encoder `A` / `B` / `SW` | `4` / `5` / `6` | Interrupção + tabela de quadratura + debounce |
| Bateria (`ADC1`) | `1` | Divisor 100k/100k (Li-ion 1S) |

*Pinos evitados propositalmente:* `0, 3, 45, 46` (strapping), `19, 20` (USB CDC / logs), `26–37` (Flash/PSRAM OPI), `38, 48` (LED RGB).

#### Adaptador HW-200 (pinagem nRF24) → ESP32-S3 (CC1101 E07-M1101D)

| Pino no HW-200 | Sinal no E07-M1101D | ESP32-S3 | Observações |
|---|---|---|---|
| `VCC` | `VCC` | `3V3` | Em 3,3 V o VCC passa direto pelo adaptador (o AMS1117 exige 5 V) |
| `GND` | `GND` | `GND` | Terra comum |
| `SCK` | `SCLK` | GPIO `12` | FSPI SCK compartilhado |
| `MO` | `SI` (MOSI) | GPIO `11` | FSPI MOSI compartilhado |
| `M1` | `SO` (MISO) | GPIO `13` | FSPI MISO compartilhado |
| `CSN` | `CSN` | GPIO `47` | Chip Select dedicado |
| `CE` | `GDO0` | *sem ligação* | Não utilizado (somente RX via registrador RSSI) |
| `IRQ` | `GDO2` | *sem ligação* | Não utilizado |

### Bancada com fonte

Ao alimentar o protótipo em bancada com fonte de bancada (sem cabo USB conectado):
- **ESP32-S3 e periféricos 3,3 V:** alimente **3,3 V direto no pino `3V3`** da placa (o pino `5V` do DevKitC-1 não fornece 5 V sem USB conectado).
- **Rádio LoRa DX-LR22:** alimente em **5 V separado** (com GND comum e capacitores de 100 µF + 0,1 µF junto ao VCC) para garantir os 22 dBm em TX.

---

## Arquitetura do Firmware

O firmware separa **lógica pura testável no host** (`lib/`, sem dependência de Arduino) do **código embarcado e drivers** (`src/`):

```text
├── platformio.ini          # Ambientes esp32s3 (firmware) e native (testes Unity)
├── src/                    # Tasks FreeRTOS, drivers de hardware e telas
│   ├── main.cpp            # Inicialização de state, spi_bus, i2c_bus, NVS e tasks
│   ├── config.h            # Pinagem, constantes e macros LOGD/LOGI/LOGW/LOGE
│   ├── radio_task.*        # Core 0: GPS, RTC poll, LoRa, protocolo, POS e bateria
│   ├── rtc.*, rtc_hw.*     # Driver DS3231 (RTClib), arbitragem 0x68/0x69 e timeNow()
│   ├── sd_task.*           # Core 0: gravação GPX no SD e trilha em PSRAM
│   ├── ui.*, ui_screens.*  # Core 1: encoder, TFT 240x320, OLED, mapa, scanner e banners
│   ├── audio.*             # Core 1: síntese I2S e fila de padrões sonoros
│   ├── imu.*, bme.*        # Core 1: ICM-20948 (WoM, bússola) e BME280 (a cada 5 s)
│   ├── cc1101.*            # Driver mínimo somente-RX do CC1101 no SPI compartilhado
│   ├── spi_bus.*, i2c_bus.*# Mutexes globais dos barramentos compartilhados + scan I2C no boot
│   └── debug_console.*     # Console serial interativo (USB CDC 115200)
├── lib/                    # Módulos puros (C++17, sem Arduino)
│   ├── protocol/           # protocol (incl. baroAlt opcional no POS), framer, lora_at, lora_link
│   ├── geo/                # Haversine, bearing, conversão UTC-3, rumo
│   ├── time/               # Prioridade de hora (GPS > RTC), RtcSyncPolicy e arbitragem 0x68/0x69
│   ├── power/              # Curva de bateria Li-ion
│   ├── ui_logic/           # Navegação, teclado 7x7, histórico, energia/timeout de tela, OLED
│   ├── map/                # Projeção slippy map, seta de borda, cache LRU
│   ├── track/              # Política de pontos, buffer de trilha, GPX, sonda SD
│   ├── audio/              # ToneSequencer (prioridades/volume) e AudioCues
│   ├── imu/                # Bússola (tilt/cal/rumo) e mount (24 orientações + assistido)
│   ├── env/                # BaroAltimeter (calibração GPS + EMA) e PressureHistory (3 h)
│   └── scanner/            # Frequência 26 MHz, RSSI dBm e ScannerModel
├── test/                   # 25 suítes Unity (228 testes rodando no PC)
├── tools/                  # Script Python para converter tiles de mapa (JPEG baseline)
└── docs/                   # Guia de mapas offline, specs de design e planos
```

### Tasks FreeRTOS

| Task | Core | Prioridade | Responsabilidade |
|---|---|---|---|
| `radio` | 0 | 3 | LoRa (AT/TX/RX), protocolo, ACK, GPS, POS automático, bateria |
| `sd` | 0 | 1 | Gravação de GPX no microSD e buffer da trilha em PSRAM |
| `audio` | 1 | 3 | Síntese de tons I2S (acima da UI para nunca picotar) |
| `ui` | 1 | 2 | Encoder, telas TFT, OLED, mapa e varredura incremental do scanner |
| `imu` | 1 | 1 | ICM-20948 (WoM via GPIO 7, bússola com TFT aceso) e BME280 a cada 5 s |

---

## Como Instalar e Compilar

### 1. Pré-requisitos

- **PlatformIO** ([PlatformIO Core CLI](https://platformio.org/install/cli) ou extensão PlatformIO no VS Code)
- **Git**
- **Python 3** (opcional — apenas para preparar os tiles de mapa offline)

### 2. Clonar o repositório

```bash
git clone https://github.com/GianAntonicci/GPS_all_in_one.git
cd GPS_all_in_one
```

### 3. Rodar os testes unitários no PC (não precisa do hardware)

```bash
pio test -e native
```

Executa todas as 25 suítes (`228` testes) validando protocolo LoRa, GPS, RTC/fonte de hora, bateria, UI, energia do display, mapa, GPX, áudio, bússola, orientação da IMU, barômetro e scanner.

### 4. Compilar o firmware para o ESP32-S3

```bash
pio run -e esp32s3
```

### 5. Gravar nos dois aparelhos e abrir o monitor serial

Conecte cada ESP32-S3 pela porta **USB nativa** (CDC) e execute:

```bash
pio run -e esp32s3 -t upload
pio device monitor -b 115200
```

> **Dicas de build (`platformio.ini` e `src/config.h`):**
> - `-DUSE_FSPI_PORT=1` em [platformio.ini](platformio.ini) é **obrigatório no ESP32-S3** para que o `TFT_eSPI` use o periférico FSPI correto (corrige crash `StoreProhibited` em `TFT_eSPI::begin_tft_write`).
> - `TFT_HAS_BL` (padrão `0` em [platformio.ini](platformio.ini) / [src/config.h](src/config.h)): com `0`, não usa LEDC nem toca no GPIO 14, oculta "Brilho" em Configurações e apaga/acorda o ST7789 por `DISPOFF`/`SLPIN` e `SLPOUT` + 120 ms + `DISPON`. Troque para `-DTFT_HAS_BL=1` (e adicione `-DTFT_BL=14 -DTFT_BACKLIGHT_ON=HIGH`) se usar um TFT com pino BL ligado ao GPIO 14.
> - `TFT_ROTATION` (padrão `0` em [platformio.ini](platformio.ini) / [src/config.h](src/config.h)): orientação retrato `240×320` do ST7789; troque para `-DTFT_ROTATION=2` se o display ficar de cabeça para baixo na montagem física.
> - `CC1101_BAND_MHZ` (padrão `433` em [src/config.h](src/config.h)): define a faixa inicial do Scanner e a faixa otimizada do módulo RF (`433`, `868` ou `915`). Nas outras faixas, a tela exibe aviso de sensibilidade reduzida.
> - `LORA_CHANNEL_HEX` em [src/config.h](src/config.h) define o canal LoRa fixo de fábrica (`"47"` = 921,15 MHz). **Os dois aparelhos precisam ser gravados com o mesmo valor.**
> - Para desativar logs de debug em produção, troque `-DDEBUG_LOG=1` por `-DDEBUG_LOG=0` em [platformio.ini](platformio.ini).
> - Para isolar o cartão SD durante testes de bancada, adicione `-DENABLE_SD=0` em `build_flags`.

---

## Preparando Mapas Offline (Cartão microSD)

O aparelho lê tiles **JPEG baseline** `256×256` em `/tiles/{z}/{x}/{y}.jpg` (PNG e JPEG progressivo aparecem como `"sem mapa"`).

1. Baixe a região desejada no formato **"OSMTracker tile storage"** (ex.: usando o MOBAC com uma fonte que permita uso offline, zooms recomendados `10` a `16`).
2. Converta e valide com o script incluso:

```bash
pip install -r tools/requirements.txt
python3 tools/prepare_tiles.py /caminho/do/atlas /caminho/saida
```

3. Formate o cartão microSD em **FAT32** e copie a pasta `/caminho/saida/tiles` para a **raiz** do cartão (`/tiles/{z}/{x}/{y}.jpg`).
4. As trilhas gravadas pelo aparelho ficam automaticamente em `/tracks/AAAAMMDD_HHMMSS.gpx`.

Consulte o guia completo em [docs/mapas-offline.md](docs/mapas-offline.md).

---

## Como Utilizar o Aparelho

### Controles do Encoder

| Gesto | Onde funciona | Ação |
|---|---|---|
| **Girar** | Menu / listas / teclado | Move o cursor |
| **Girar** | Tela **Mapa** | Muda o nível de zoom (entre os zooms existentes no SD) |
| **Girar** | Tela **Scanner** | Alterna a faixa (`433 MHz` ↔ `868 MHz` ↔ `915 MHz`) |
| **Clique curto** | Qualquer tela | Seleciona / confirma / volta (no Mapa e Scanner, volta ao menu) |
| **Clique curto** | Tela apagada | Apenas acorda o TFT (evita cliques acidentais no bolso) |
| **Segurar ≥ 2 s** | **Qualquer tela** (com TFT aceso) | Volta imediatamente para o **menu principal** |

### Primeiro Uso (Configurar os 2 Aparelhos)

1. Ligue os dois aparelhos. Cada um gera um ID padrão de 2 caracteres a partir do MAC (ex.: `A1`, `B7`).
2. Se por acaso os dois tiverem o mesmo ID (o OLED e as Configurações exibem alerta de conflito), abra **Configurações → ID**, ajuste um deles e confirme (o aparelho reinicia automaticamente).
3. Ajuste **Brilho** (se `TFT_HAS_BL=1`), **Volume** e **Declinação magnética** (padrão `-21,5°` para São Paulo) em **Configurações** (o volume dá prévia sonora ao girar; volume `0` silencia todos os sons).
4. Configure **Configurações → Orientação IMU** (se a placa ICM-20948 não estiver na posição padrão) — veja a seção abaixo.
5. Execute **Configurações → Calibrar bússola** girando o aparelho em formato de **8** em todas as direções por ~20 s para salvar offsets/escalas na NVS (sempre recalibre após mudar a orientação da IMU).

### Montagem e Orientação da IMU (ICM-20948)

O firmware usa o seguinte **referencial lógico do aparelho** (regra da mão direita):
- **`+X`**: aponta para o **topo da tela** (frente do aparelho);
- **`+Y`**: aponta para a **esquerda da tela**;
- **`+Z`**: aponta **para cima** (saindo perpendicularmente da tela).

A placa do ICM-20948 pode ser fixada em qualquer uma das **24 orientações de 90°** dentro da caixa (padrão em `src/config.h`: `IMU_MOUNT_DEFAULT = 0` / `PLACA_PADRAO`, sobrescrito pela NVS). O remapeamento é aplicado ao acelerômetro, giroscópio e magnetômetro (já após a correção interna Y/Z do AK09916) antes de qualquer cálculo de rumo ou inclinação.

**Como configurar pelo modo assistido (recomendado):**
1. Abra **Configurações → Orientacao IMU → Modo assistido (2 passos)**.
2. **Passo 1:** deixe o aparelho deitado sobre uma mesa com a **tela para cima** e clique no encoder (detecta `+Z`).
3. **Passo 2:** incline o **topo da tela para baixo** (~90°) e clique no encoder (detecta `-X` → `+X`).
4. O aparelho calcula e salva a orientação automaticamente na NVS, invalida a calibração anterior da bússola e avisa **"Recalibre a bussola"**.

**Como conferir pelo console serial:** digite `imu axes` no monitor serial (1 Hz até apertar Enter) e verifique:
- tela para cima → `az ≈ +1.00 g`;
- topo da tela para baixo → `ax ≈ -1.00 g`.

---

## Console de Debug Serial (USB 115200 bps)

Com `-DDEBUG_LOG=1`, você pode operar e inspecionar o aparelho pelo monitor serial:

| Comando | Ação |
|---|---|
| `status` | Exibe estado de `lora`, `rtc`, fonte de `hora`, `imu` (e endereço), `mag`, `bme` (e endereço), `cc1101`, último contato, RSSI e distância/rumo até o amigo |
| `sensors` | Exibe detalhes do DS3231 RTC e fonte de hora, ICM-20948 (orientação, bússola, calibração, declinação), BME280 (temp, umidade, pressão, tendência 3 h, altitude barométrica) e rumo atual + fonte |
| `imu axes` | Mostra a orientação atual e, a 1 Hz (até apertar Enter), aceleração remapeada `(ax, ay, az)` em `g` e rumo para conferir a montagem |
| `gps` | Exibe fix, satélites, coordenadas, altitude, velocidade, rumo, hora UTC-3 e bateria |
| `ping` | Envia um `PING` ao outro aparelho |
| `msg <texto>` | Envia uma mensagem curta (até 48 caracteres ASCII) |
| `pos <lat> <lon>` | Envia uma posição manual (útil para testar em ambiente fechado sem fix GPS) |

---

## Roteiro de Testes na Bancada (Primeira Montagem)

Como o firmware foi desenvolvido e validado com testes nativos antes da montagem física, siga esta ordem ao ligar o hardware pela primeira vez:

1. **Boot & Serial:** conecte o USB, verifique o scan I2C no boot (esperados `0x3C` OLED, `0x68` DS3231, `0x69` ICM-20948 com `AD0` em `3V3`, `0x76/0x77` BME280) e rode `status` e `sensors` — confira `lora=ok`, `rtc=ok`, `hora=RTC` (antes do fix GPS), `imu=ok(0x69)`, `bme=ok`, `cc1101=ok` e leitura de bateria (`gps`). Desligue a alimentação por alguns minutos e ligue novamente para confirmar que o DS3231 mantém a hora e que o OLED exibe o relógio imediatamente no boot.
2. **LoRa (2 aparelhos):** teste `ping`, `msg ola` e `pos` pelo serial; confirme que o `AT+DRSSI1` traz o RSSI e que a tensão no VCC do DX-LR22 se mantém ≥ 5 V durante TX.
3. **Display (retrato 240×320), OLED e Encoder:** confirme orientação retrato do ST7789 (ajuste `TFT_ROTATION=2` se ficar de cabeça para baixo), confira todas as telas (Menu vertical, Amigo, Mensagens + teclado 7×7, Mapa, GPS com fonte da hora, Scanner horizontal, Configurações), leitura do OLED `0x3C`, giro do encoder, clique curto e toque longo (≥ 2 s volta ao menu principal).
4. **Áudio I2S:** teste clique em Configurações e recebimento de mensagem (volume `0` deve silenciar todos os sons; volume > 0 deve tocar limpo, sem estalos).
5. **Mapa e microSD:** insira o cartão FAT32 com `/tiles/`, abra **Mapa**, teste zoom, remova/reinsira o cartão e confira a gravação de `/tracks/*.gpx` após obter fix GPS ao ar livre.
6. **IMU e Bússola (ICM-20948):** execute **Configurações → Calibrar bússola** girando em 8 por 20 s, confirme que a seta na tela **Amigo** gira em tempo real parado (sem aviso "rumo antigo") e verifique o rumo com `sensors`. Aguarde o TFT apagar (30 s) e mexa o aparelho (deve acordar via WoM no GPIO 7). Ajuste `kWomThreshold` se necessário.
7. **Barômetro (BME280):** confira temperatura, umidade, pressão e seta de tendência na tela **GPS** e em `sensors`. Ao ar livre com fix bom (`>= 6` satélites, `HDOP <= 2.0`), verifique a calibração automática da altitude barométrica e o envio no pacote `POS`.
8. **Scanner CC1101:** abra **Scanner**, alterne entre 433 / 868 / 915 MHz, transmita uma mensagem no segundo aparelho em 921,15 MHz para ver o pico subir na faixa de 915 MHz, e confirme que TFT e SD seguem funcionando normalmente após sair da tela.

---

## Documentação de Design

- [Design geral do dispositivo](docs/superpowers/specs/2026-11-25-dispositivo-gps-lora-design.md)
- [Etapa 3 — Interface, encoder e OLED](docs/superpowers/specs/2026-11-25-etapa3-ui-design.md)
- [Etapa 4 — Mapa offline, trilha GPX e SD](docs/superpowers/specs/2026-11-25-etapa4-mapa-gpx-design.md)
- [Etapa 5a — Áudio I2S](docs/superpowers/specs/2026-11-25-etapa5a-audio-design.md)
- [Etapa 5b — IMU (MPU6050)](docs/superpowers/specs/2026-11-25-etapa5b-imu-design.md)
- [Etapa 5c — Scanner CC1101 (somente RX)](docs/superpowers/specs/2026-11-25-etapa5c-scanner-design.md)
- [Guia de mapas offline](docs/mapas-offline.md)
