---
name: compilar
description: Compila e grava o firmware do sumo-sdk (PlatformIO, ESP32) e resolve os erros comuns de build, principalmente no Windows. Use quando pedirem para compilar, buildar, gravar, fazer upload, ou quando o build falhar.
---

# Compilar e gravar

## Os envs

Cada robô tem 3 envs no `platformio.ini`:

| Env | Firmware |
|---|---|
| `<robo>` | AUTO (luta autônoma + site por BLE) |
| `<robo>_rc` | RC (controle de videogame) |
| `<robo>_sensores` | teste de sensores no serial |

O código comum está em `core/`. O que é de um robô está em `robots/<robo>/`. O env escolhe a pasta pelo `custom_robot`.

**Compile só o que mudou:**
- Mexeu em `robots/<robo>/rc.hpp` → `<robo>_rc` (e `<robo>`, porque o AUTO também inclui o `rc.hpp`).
- `macros.hpp`, `robot.hpp` → `<robo>` e `<robo>_rc`.
- `auto.hpp`/`auto.cpp` → `<robo>`.
- `sensor_test.cpp` → `<robo>_sensores`.
- Algo em `core/` → um AUTO e um RC de robôs diferentes. Os 12 o CI compila sozinho no PR (skill `mandar-pra-main`); não precisa compilar todos na sua máquina.

## Comandos

```
pio run -e arruela                 # só compila
pio run -e arruela -t upload       # compila e grava
pio device monitor -b 115200       # serial
```

O `Makefile` tem atalhos que **compilam e gravam**: `make arruela` (AUTO), `make arruela-rc` (RC), `make sensores-arruela` (grava o teste de sensores e abre o serial), `make monitor`. `make todos` só compila os 12 envs, e demora.

**No Git Bash** (inclusive o terminal do Claude Code no Windows), o `pio` não está no PATH. Use:
```
~/.platformio/penv/Scripts/pio.exe run -j 1 -e arruela
```

## Máquina fraca

- Use `-j 1` (um arquivo por vez). Com mais, falta RAM e o build morre no meio.
- O primeiro build de cada env baixa e compila as bibliotecas: 4 a 5 minutos. Os seguintes são rápidos.
- Num agente de IA, rode o build em primeiro plano ou acompanhe a saída: em segundo plano o sistema pode matar o processo por falta de memória.
- Cada env ocupa espaço em `.pio/`. Com disco cheio, apague `.pio/build/<env>` dos envs que não está usando.

## Erros comuns

| Erro | Causa | Solução |
|---|---|---|
| Erros sem sentido no Windows, caminho cortado, "No such file" em arquivo que existe | Limite de 260 caracteres do Windows, ou acento/espaço no nome do usuário | Crie `platformio.local.ini` na raiz (fica fora do git) com `[platformio]` e `core_dir = C:/pio`. Ver o README. Nunca ponha isso no `platformio.ini`: o CI roda em Linux. |
| `pio: command not found` | Git Bash sem o pio no PATH | Use o caminho completo acima. |
| `static assertion failed: Este robo tem arma...` | Macro num botão que controla a arma no `rc.hpp` | Deixe bola, setas cima/baixo e R3 com `SEM_MACRO`. |
| `'MACRO_X' was not declared` no `rc.hpp` ou no `ABERTURAS` | Nome digitado diferente do `macros.hpp` | Copie o nome exato de lá. |
| `No option 'custom_robot'` | Env novo sem `custom_robot` | Todo env precisa de `custom_robot = <pasta em robots/>`. |
| Upload: `Failed to connect` / `Timed out waiting for packet header` | ESP32 não entrou em modo de gravação | Segure o botão BOOT da placa quando aparecer `Connecting...`. Confira o cabo (precisa ser de dados) e a porta. |
| Build "travado" em `Scanning dependencies` | Normal no primeiro build | Espere. |

## Antes de entregar

- O build do que você mudou passou.
- Testou no robô (bancada, depois dohyo). Compilar não prova que funciona.
