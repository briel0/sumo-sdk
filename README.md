# SUMO-SDK

Firmware modular para os robôs de Mini Sumô da **TamanduTech**, baseados em ESP32. Um único codebase compila para vários robôs (Caipora, Smoker, Arruela, Marola e Fuego) através de perfis independentes: cada robô é uma pasta em `robots/`, e a infra em `core/` lê de `Config::` sem saber qual robô está compilando.

Cada robô tem dois firmwares: **AUTO** (autônomo, configurado pelo celular via Bluetooth Low Energy antes do round) e **RC** (pilotado com controle de PS4/Xbox via Bluepad32). Toda a lógica de combate roda em máquinas de estados não bloqueantes.

---

## Robôs

| Robô | Sensores | Arma |
|---|---|---|
| **Caipora** | 4× VL53L0X (ToF), LDR frontal | 1 servo |
| **Smoker** | 3× JS40F, TSSP4038 (IR), 2× QRE1113 (linha) | 2 servos |
| **Arruela** | 3× JS40F, VL53L0X, 2× QRE1113 (linha) | sem arma |
| **Marola** | 3× LDR, 2× QRE1113 (linha) | 1 servo |
| **Fuego** | BMI088 (giroscópio) — sem RC | sem arma |

## Como compilar e gravar

Para começar do zero:

1. Instale o [Git](https://git-scm.com/downloads), o [VS Code](https://code.visualstudio.com) e, dentro do VS Code, a extensão **PlatformIO IDE** (ela instala o compilador e o resto sozinha).
2. Instale o driver USB-serial da placa (CP210x ou CH340, depende do ESP32). Sem ele o computador não enxerga a porta na hora de gravar.
3. Baixe o código: `git clone https://github.com/briel0/sumo-sdk.git`.
4. No Windows, crie o `platformio.local.ini` (abaixo) antes do primeiro build.

O primeiro build de cada env baixa o compilador e as bibliotecas e leva de 4 a 5 minutos; os seguintes são rápidos. Cada robô tem três *environments*:

| Env | O que é |
|---|---|
| `<robo>` | Firmware AUTO (`core/main_auto.cpp`) |
| `<robo>_rc` | Firmware RC (`core/main_rc.cpp`) |
| `<robo>_sensores` | Teste de bancada: lê todos os sensores e imprime no serial |

```sh
pio run -e arruela -t upload        # AUTO da Arruela
pio run -e arruela_rc -t upload     # RC da Arruela
pio device monitor -b 115200
```

O `Makefile` tem atalhos (`make caipora`, `make sensores-smoker`, `make monitor`...). No Windows o `make` não vem com o Git Bash; sem ele, use os comandos `pio` acima.

**Windows:** crie na raiz um arquivo `platformio.local.ini` (ele fica fora do git) com:

```ini
[platformio]
core_dir = C:/pio
```

Isso faz o PlatformIO guardar compilador e bibliotecas em `C:/pio`. O caminho padrão (`C:\Users\<nome>\.platformio`) estoura o limite de 260 caracteres do Windows e quebra com espaço ou acento no nome do usuário, com erros que não dizem nada sobre a causa.

> AUTO e RC usam frameworks diferentes: o Arduino-ESP32 padrão no AUTO (precisa do Bluedroid para o BLE) e o fork do Bluepad32 no RC (BTstack). Alternar entre envs AUTO e RC faz o PlatformIO trocar o framework instalado, então o primeiro build depois da troca demora mais.

## Usando o robô

### Modo AUTO

1. Ligue o robô. Os LEDs ficam em onda enquanto ele espera a configuração.
2. Abra o site de configuração (`ui/index.html`, publicado no GitHub Pages) num navegador com Web Bluetooth (Chrome/Edge) e conecte no robô pelo nome.
3. Escolha a estratégia de saque, o lado, a distância, o atraso de largada e se a arma abre. O site também testa motores, macros e sensores ao vivo.
4. Envie. O robô desliga o rádio e fica em `READY`, esperando o IR do juiz.

Controle IR:

| Botão | Ação |
|---|---|
| 1 | Ready |
| 2 | Largada |
| 3 | Stop (para os motores e reinicia o robô) |

### Modo RC

Ligue o robô e pareie o controle (o primeiro controle que conectar é aceito).

| Controle | Ação |
|---|---|
| Gatilho direito / esquerdo | Acelera / ré |
| Stick esquerdo | Vira |
| X | Acelerador digital a 100% |
| Quadrado / Triângulo | Macro 1 da tabela, lado esquerdo / direito |
| Direcional ↑ / ↓ | Arma / recolhe a arma |
| R3 | Recolhe a arma |
| Bola | Trava/destrava o auto-desarme (a arma abre sozinha quando o robô anda) |
| Start segurado 0,7 s | Avança a polaridade dos motores (ver `MotorPolarity` abaixo) |

## Estrutura

```text
📦 SUMO-SDK
├── 📂 robots/             ← o que a equipe mexe: uma pasta por robô (ver abaixo)
├── 📂 core/               A infra, que serve a todos os robôs
│   ├── main_auto.cpp      Firmware AUTO
│   ├── main_rc.cpp        Firmware RC
│   ├── 📂 defs/           Config.hpp (junta o perfil do robô), RobotTypes.hpp (tipos compartilhados)
│   ├── 📂 hardware/       Drive, MotorPolarity, Receiver, IRreader, StatusLED, servos e armas
│   │   └── 📂 sensors/    JS40F, LDR, QRE1113, ToFSensor (VL53L0X), TSSP4038
│   ├── 📂 modes/          AutoMode, BenchPanel, RCMode, CombatStrategy (interface)
│   └── 📂 services/       BleConfigServer (site via BLE), MotionPlayer (macros)
├── 📂 docs/               decisoes.md: o porquê das escolhas de arquitetura
├── 📂 ui/                 Site de configuração (Web Bluetooth)
├── 📂 brand/              Identidade visual da TamanduTech
├── 🛠️ Makefile
└── ⚙️ platformio.ini      Envs de cada robô a partir de bases comuns
```

No `core/`, cada peça tem o `.hpp` e o `.cpp` lado a lado.

Cada robô em `robots/<robo>/` tem sempre os mesmos arquivos:

| Arquivo | O que tem |
|---|---|
| `robot.hpp` | A máquina: nome, pinos, motores, servos e sensores. |
| `rc.hpp` | A pilotagem no RC: velocidade máxima, giro parado, curva e ré. |
| `macros.hpp` | As macros de movimento: as aberturas que aparecem no site (tabela `ABERTURAS`) e as fugas de borda. |
| `auto.hpp` / `auto.cpp` | A estratégia autônoma: as buscas (tabela `BUSCAS`, que o site lista), o ataque e a fuga de borda. |
| `sensor_test.cpp` | O firmware de bancada dos sensores (env `<robo>_sensores`). |

O `caipora_rc/` não tem `auto` nem `sensor_test`: é só o perfil do RC do Caipora, que usa pinos e servo próprios.

### Peças principais

| Componente | O que faz |
|---|---|
| `Config.hpp` | Inclui o `robot.hpp`, o `rc.hpp` e o `macros.hpp` do robô. Qual robô é vem do `custom_robot` do env, que põe a pasta dele no caminho de includes. |
| `Drive` | Controla os dois motores (ponte H A4950) via MCPWM a 20 kHz. `setSpeed(esq, dir)` de -100 a 100, com freio ativo em 0; `spin(lado, v)` gira parado. |
| `MotorPolarity` | Corrige motor invertido ou lados trocados sem mexer nos pinos. Guarda a correção na NVS, que sobrevive a reflash. |
| `MotionPlayer` | Executa sequências de movimento (`{vel esq, vel dir, ms}`) sem bloquear o loop. Usado nas macros do RC e nas aberturas do AUTO. |
| `AutoMode` | A máquina de estados do AUTO e o LED de status. |
| `BenchPanel` | Os botões de bancada do site: testar macro, motor e sensores, armar/desarmar, ciclar a polaridade. |
| `CombatStrategy` | Interface das estratégias: `init()`, `configure()` (recebe o pacote do site) e `engage()` (um frame de combate). Motores e arma chegam pelo construtor. |
| `BleConfigServer` | Servidor GATT que o site usa. É o único que conhece os bytes do protocolo e os converte em `AutoStrategy`. |
| `Receiver` | Lê o controle via Bluepad32: eixos com zona morta e botões com detecção de borda. |
| `WeaponSystem` | Agrupa os servos da arma e cuida do ciclo armar → relaxar sozinho. |

## Máquina de estados do AUTO

```text
SelectingStrategy ── site conectado por BLE: testes de motor/macro/sensor (BenchPanel)
    │ (pacote do site recebido)
    ▼
DisconnectingRadio ── 500 ms para o rádio responder, depois desliga o BLE
    ▼
Ready ── espera o IR (1 = ready, 2 = largada)
    │ (largada: a arma abre se o site pediu)
    ▼
Opening ── atraso de largada + macro de abertura escolhida no site
    │ (macro terminou)
    ▼
Fighting ── CombatStrategy::engage() do robô: busca, ataque e fuga de borda
```

O IR 3 para tudo e reinicia o robô em qualquer estado.

## Como adicionar um novo robô

Com o Claude Code, a skill `novo-robo` entrevista você sobre o robô (placa, motores, sensores, arma) e faz os passos abaixo. Na mão:

1. Copie a pasta de um robô parecido em `robots/` e ajuste o `robot.hpp` (nome, pinos, servos, sensores), o `rc.hpp`, o `macros.hpp` (aberturas e fugas de borda) e o `sensor_test.cpp` (só os sensores que ele tem).
2. Renomeie a estratégia no `auto.hpp`/`auto.cpp` (`MeuRoboAuto`), que implementa `CombatStrategy`. O construtor recebe `Drive&` e `WeaponSystem&` e repassa para a base. No fim do `auto.hpp`, aponte o `ActiveAuto` para ela:
   ```cpp
   using ActiveAuto = MeuRoboAuto;
   ```
3. No `platformio.ini`, crie os três envs estendendo as bases:
   ```ini
   [env:meurobo]
   extends = auto
   custom_robot = meurobo

   [env:meurobo_sensores]
   extends = sensores
   custom_robot = meurobo

   [env:meurobo_rc]
   extends = rc
   custom_robot = meurobo
   ```
   Acrescente os três envs na `matrix.env` de `.github/workflows/build.yml` (sem isso o CI não compila o robô novo) e o robô em `ROBOTS` no `Makefile`. Nada no `core/` precisa mudar.
4. Robô sem algum recurso declara isso no perfil (por exemplo `PIN_SENSOR_POWER = -1`), nunca com `#if` no código comum.

## Decisões de arquitetura

O porquê das escolhas que atravessam vários arquivos está em [`docs/decisoes.md`](docs/decisoes.md): AUTO e RC separados, BLE com Bluedroid, as duas tasks (Bluedroid e `loop()`), readout espaçado, quando a arma abre, perfil por robô e convenção de nomes.

**Por que o motor invertido não se corrige trocando pino?**
Os pinos de cada robô são fixos no perfil, e todas as macros e estratégias foram calibradas em cima deles. O `MotorPolarity` aplica a correção (inverter esquerda, inverter direita, trocar lados) sobre a velocidade, logo antes do `Drive`, e guarda na NVS.

**Por que o JS40F não usa `digitalRead()`?**
O sensor é lido direto dos registradores `GPIO.in`/`GPIO.in1` do ESP32, sem a validação de pino e o overhead do `digitalRead()` do Arduino.

**Por que nada de `delay()` no combate?**
Macros, aberturas e leituras lentas (como os VL53L0X no I2C) são cadenciados por `millis()` dentro das máquinas de estado. Assim o loop de combate nunca fica parado esperando, e o robô reage aos sensores e ao IR a cada volta.

## Dependências

Gerenciadas pelo PlatformIO, com versões fixas no `platformio.ini`:

* **[Bluepad32](https://github.com/ricardoquesada/bluepad32)**: controles PS4/Xbox via Bluetooth (só no firmware RC).
* **[IRremote](https://github.com/Arduino-IRremote/Arduino-IRremote)**: leitura do controle IR do juiz.
* **[ESP32Servo](https://github.com/madhephaestus/ESP32Servo)**: PWM dos servos da arma.
* **[FastLED](https://github.com/FastLED/FastLED)**: fita de LEDs de status.
* **[VL53L0X](https://github.com/pololu/vl53l0x-arduino)** (Pololu): sensores de distância ToF.

Meus parabéns se chegou até aqui!
