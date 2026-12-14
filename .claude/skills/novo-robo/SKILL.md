---
name: novo-robo
description: Cria um robô novo no sumo-sdk (pasta em robots/, envs no platformio.ini, CI), depois de entrevistar a pessoa sobre como o robô é — placa, motores, sensores, arma, tática inicial. Use quando pedirem um robô novo, um perfil novo, "adicionar o robô X" ou copiar um robô existente para outro.
---

# Robô novo

Um robô é uma pasta em `robots/<robo>/` mais três envs no `platformio.ini`. O `core/` não muda: ele lê tudo de `Config::` sem saber qual robô está compilando. Se algo do robô novo parece pedir mudança no `core/`, pare e avise: é outra tarefa (sensor sem driver, placa diferente), não parte desta.

São duas fases: **entrevista** e **montagem**. Não escreva arquivo nenhum antes de a entrevista terminar e a pessoa confirmar o resumo.

## Fase 1 — Entrevista

Quem pede um robô novo quase nunca tem tudo decidido, e um pino errado só aparece com o robô na mesa. Entreviste como uma árvore de decisões:

- **Uma pergunta por mensagem.** Nunca junte duas.
- Escolha a pergunta que mais decide o resto (ex.: "qual robô copiar" decide metade dos arquivos).
- Formato:

  ```
  ❓ **P<n>** - **<título>**: <pergunta, com as opções quando houver>

  ➡️ <sua recomendação>
  ```

  Escreva de forma que "sim" aceite a recomendação. Numere seguido (P1, P2...) para a pessoa ver o progresso.
- **Fato você descobre, decisão a pessoa toma.** Não pergunte o que dá para ler no repositório (quais drivers de sensor existem, que pinos os outros robôs usam, o que a placa do Smoker tem). Pergunte o que só ela sabe: como o robô físico é.
- Quem responde pode ser iniciante. Se a resposta for "não sei", explique em uma frase o que a escolha muda e onde descobrir (ex.: "olhe na placa qual GPIO vai no IN1 da ponte H"). Pino ainda não definido pode ficar como pendência marcada no código, mas diga isso no resumo.

### O que precisa sair da entrevista

A ordem é sua; pule o que uma resposta anterior já resolveu.

1. **Nome** do robô (aparece no site) e nome da pasta (minúsculas, sem acento: `robots/tatu/`, envs `tatu`, `tatu_rc`, `tatu_sensores`).
2. **Robô base para copiar**: o mais parecido no hardware. Leia os `robot.hpp` e recomende um:
   - Arruela: 3× JS40F + VL53L0X + 2 linhas, sem arma.
   - Smoker: 3× JS40F + 3 IR passivos + 2 linhas, 2 servos 360.
   - Marola: 3× LDR + 2 linhas, 1 servo.
   - Caipora: 4× VL53L0X + LDR, 1 servo, sem sensor de linha.
3. **Placa**: é a mesma de algum robô? Tem o transistor que liga os sensores (`PIN_SENSOR_POWER`, ou `-1` se não tem)? Tem fita de LED de status (pino e quantos LEDs)?
4. **Motores**: os 4 pinos da ponte H (`LEFT_POS_PIN`, `LEFT_NEG_PIN`, `RIGHT_POS_PIN`, `RIGHT_NEG_PIN`). Motor girando ao contrário **não** se corrige trocando pino: o `MotorPolarity` corrige pelo site na bancada.
5. **Sensores de adversário**: quais, quantos, em que pino. Só existem drivers para JS40F, LDR, QRE1113, VL53L0X (`ToFSensor`) e TSSP4038 em `core/hardware/sensors/`. Sensor fora dessa lista precisa de driver novo no `core/`: avise e trate como tarefa separada.
6. **Sensores de linha** (QRE1113): tem? Quais pinos? Vão no ADC1 (GPIO 32 a 39), como em todos os robôs: o ADC2 divide hardware com o rádio do ESP32 e falha com ele ligado.
7. **Arma**: tem? Quantos servos, de posição ou 360 (`ServoKind`), pinos, ângulos de recolhe e arma. Sem arma: `NUM_SERVOS = 0`.
8. **RC**: os pinos do RC são os mesmos do AUTO? Se não, o robô precisa de uma pasta `<robo>_rc/` própria, como o `caipora_rc/`. Quase sempre são os mesmos.
9. **Tática inicial**: que aberturas e que busca ele começa tendo. Recomende copiar as do robô base e trocar depois (skills `nova-abertura` e `nova-busca`). Robô novo não precisa estrear com tática nova.

Confira os pinos contra as armadilhas do ESP32 e avise se cair numa delas:
- 6 a 11: memória flash. Nunca usar.
- 34 a 39: só entrada, sem pull-up. Servem para sensor, nunca para motor, servo ou LED.
- 0, 2, 5, 12, 15: strapping. Um sensor segurando o nível errado no boot impede a placa de subir.
- 13 é o receptor IR do juiz, e 2 é o LED da placa, nos builds de todos os robôs (`build_flags` do `platformio.ini`).
- Dois componentes no mesmo pino.

### Fim da entrevista

Mostre um resumo curto (tabela de pinos, sensores, arma, robô base, pendências) e pergunte se está certo. Só passe para a montagem com um "sim".

## Fase 2 — Montagem

1. **Branch** a partir da `main` atualizada: `feat/robo-<robo>` (skill `mandar-pra-main`).
2. **Copie a pasta do robô base** para `robots/<robo>/` e ajuste:
   - `robot.hpp`: `ROBOT_NAME`, pinos, `PIN_SENSOR_POWER`, LED, `NUM_SERVOS` e `SERVOS[]`, limiares dos sensores de linha. Comentário em todo pino que tiver motivo (strapping, ADC1).
   - `rc.hpp`: os valores do base servem de partida. Em `RC_MACROS`, sem arma todos os botões podem ter macro; com arma, os botões da arma ficam `SEM_MACRO` (o build acusa se não ficarem).
   - `macros.hpp`: as aberturas combinadas e as fugas de borda (se tem linha). Diga no comentário que os tempos vieram do robô base e ainda não foram calibrados.
   - `auto.hpp`/`auto.cpp`: renomeie a classe para `<Robo>Auto`, deixe só os sensores que o robô tem, as buscas combinadas na tabela `BUSCAS` (a primeira é a padrão) e aponte `using ActiveAuto = <Robo>Auto;`. Tire tudo que dependa de sensor que ele não tem.
   - `sensor_test.cpp`: só os sensores dele, lendo os pinos do `Config::`.
   - Pinos pendentes: use o do robô base e marque `// TODO(pino): confirmar na placa`.
3. **`platformio.ini`**: os três envs no fim, no mesmo padrão dos outros:
   ```ini
   ; --- <Robo> ----------------------------------------------------------------
   [env:<robo>]
   extends = auto
   custom_robot = <robo>

   [env:<robo>_sensores]
   extends = sensores
   custom_robot = <robo>

   [env:<robo>_rc]
   extends = rc
   custom_robot = <robo>
   ```
4. **CI**: acrescente os três envs na `matrix.env` de `.github/workflows/build.yml`. Sem isso o CI não compila o robô novo e um erro nele passa despercebido.
5. **Makefile**: acrescente o robô em `ROBOTS`.
6. **README**: uma linha na tabela "Robôs" (sensores e arma).
7. **Compile os três envs** do robô (skill `compilar`). Erro comum: sobrou referência a sensor do robô base no `auto.cpp` ou no `sensor_test.cpp`.
8. Commits em inglês, por exemplo `feat(<robo>): add robot profile`, e PR pela skill `mandar-pra-main`. No PR, liste as pendências (pinos a confirmar, tempos não calibrados).

## Depois de pronto — primeira vez na bancada

Passe isto para a pessoa no fim:
1. Grave o `<robo>_sensores` e confira cada sensor no serial, mexendo a mão na frente.
2. Grave o AUTO, conecte pelo site e use o teste de motor: roda girando ao contrário se corrige na polaridade do site, não no código.
3. Calibre os limiares de linha no dohyo (skill `calibrar`).
4. Só então o RC e as aberturas no chão.
