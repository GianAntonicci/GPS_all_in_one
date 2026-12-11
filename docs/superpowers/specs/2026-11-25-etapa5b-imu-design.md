# Design — Etapa 5b: IMU 9DoF (ICM-20948) e Barômetro (BME280)

Data: 2026-11-25 (atualizado: ICM-20948 + BME280) · Complementa `2026-11-25-dispositivo-gps-lora-design.md` e `2026-11-25-etapa5a-audio-design.md`

Segunda parte da etapa 5 (5a áudio concluída, **5b IMU + Barômetro**, 5c scanner CC1101).

## Intenção

Fornecer despertar automático do TFT por movimento, bússola com compensação de inclinação (para que a seta até o amigo funcione mesmo parado) e telemetria ambiental/barométrica, mantendo baixo consumo de bateria.

## Arquitetura e Decisões

- **Barramento I2C compartilhado (`src/i2c_bus`):** OLED (`0x3C`), ICM-20948 (`0x68`/`0x69`) e BME280 (`0x76`/`0x77`) dividem `Wire` (SDA 8, SCL 18, 400 kHz) sob `i2cLock()` / `i2cUnlock()`. `i2cBusScan()` registra todos os endereços presentes no boot; a ausência de qualquer sensor é tolerada e exibida como `"--"`.
- **Task `imu` dedicada (core 1, prioridade 1, stack 6144):**
  - **TFT apagado (sem calibração nem monitor `imu axes`):** limpa o latch de interrupção do ICM-20948 e dorme em `ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5000))` — acorda imediatamente via ISR no GPIO 7 (Wake-on-Motion) para chamar `uiWakeScreen()`, ou a cada 5 s para ler o BME280.
  - **TFT aceso / monitor `imu axes`:** lê ICM-20948 a 10 Hz (`100 ms`) para atualizar a bússola com compensação de inclinação.
  - **Calibração da bússola (~20 s):** lê a 20 Hz (`50 ms`) para coletar amostras suficientes enquanto o usuário gira o aparelho em 8.
- **ICM-20948:** biblioteca `sparkfun/SparkFun 9DoF IMU Breakout - ICM 20948 - Arduino Library`, autodetectado em `0x68` (AD0=0) ou `0x69` (AD0=1). Acelerômetro em ±4 g e Wake-on-Motion (`WOMLogic` / `WOMThreshold`) no GPIO 7 (ativo alto, latched).
- **Bússola (AK09916 interno):** lógica pura em `lib/imu/compass.{h,cpp}` (compensação de inclinação usando o acelerômetro, calibração hard-iron/soft-iron em modo "Calibrar bússola" de ~20 s, declinação magnética configurável com padrão `-21,5°` para São Paulo, ambos salvos na NVS). Seleção de fonte de rumo: `gps.course` quando há fix e velocidade ≥ 1,5 km/h; bússola calibrada quando parado (< 1,5 km/h) ou sem fix (removendo o aviso `"rumo antigo"`).
- **Orientação de montagem configurável (`lib/imu/mount.{h,cpp}`):** remapeamento de eixos em 24 rotações próprias de 90° (`det = +1`) aplicado a acelerômetro, giroscópio e magnetômetro (após correção Y/Z do AK09916) antes de qualquer cálculo. Padrão `IMU_MOUNT_DEFAULT` em `src/config.h` sobrescrito pela NVS; configurável em **Configurações → Orientacao IMU** (preset manual ou modo assistido em 2 passos: tela para cima → `+Z`, topo para baixo → `-X`). Alterar a orientação invalida a calibração da bússola e avisa `"Recalibre a bussola"`. Comando serial `imu axes` exibe aceleração remapeada e rumo a 1 Hz até Enter.
- **BME280 (`src/bme.{h,cpp}` + `lib/env/baro_logic.{h,cpp}`):** biblioteca `adafruit/Adafruit BME280 Library`, autodetectado em `0x76` (alternativo `0x77`). Lido a cada 5 s em modo *forced* pela task `imu` (mesmo se o ICM-20948 estiver ausente). Fornece temperatura, umidade, pressão com histórico circular de 3 h (tendência `↑ / → / ↓` e alerta de queda rápida > 2 hPa/3 h) e altitude barométrica suavizada e calibrada pelo GPS (`sats >= 6`, `HDOP <= 2.0`), exibida como principal na tela GPS e enviada como campo opcional no pacote `POS`.

## Testes

- **Host:**
  - `test/test_compass/`: direções cardeais, declinação, compensação de inclinação, calibração hard/soft-iron e seleção de fonte de rumo;
  - `test/test_mount/`: 24 rotações próprias únicas, invariância do rumo sob todas as montagens e modo assistido em 2 passos;
  - `test/test_baro/`: altitude barométrica, calibração GPS + EMA, histórico de pressão 3 h e alerta de queda rápida.
- **Firmware:** `pio run -e esp32s3` compila sem erros ou warnings novos.
- **Hardware (depois):**
  - com TFT apagado, pegar/mexer o aparelho acorda a tela via GPIO 7;
  - calibrar bússola e conferir seta em tempo real na tela Amigo e em `sensors` / `imu axes`;
  - conferir leituras do BME280 na tela GPS e em `sensors`.
