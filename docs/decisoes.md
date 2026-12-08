# Decisões de arquitetura

O porquê das escolhas que atravessam vários arquivos. Restrições locais
(limiares, ordem de passos de uma macro) ficam comentadas no próprio código;
a história de como se chegou aqui está no `git log`.

## AUTO e RC são firmwares separados

`src/main.cpp` é o AUTO e `src/tools/RCFirmware/main.cpp` é o RC; trocar de
modo é reflash. Quando os dois viviam no mesmo binário, o Bluepad32 (BTstack,
escaneando controles o tempo todo) e o servidor de configuração disputavam o
mesmo rádio: os comandos HCI de advertising voltavam OK, mas o robô não
aparecia em nenhum scanner, nem no nRF Connect. Separando, o AUTO não linka
Bluepad32/BTstack e usa o BLE nativo da Espressif (Bluedroid) sozinho.

Consequência no `platformio.ini`: os envs AUTO limpam `platform_packages` (framework
padrão, com Bluedroid); os envs RC e de sensores usam o fork do framework com
Bluepad32.

## Configuração pelo site via BLE

O `BleConfigServer` expõe uma única characteristic (serviço `0000FF10`,
characteristic `0000FF11`) com um protocolo pequeno: o WRITE traz 1 byte de
comando e o payload, e a resposta fica pronta para o READ seguinte. A tabela
de comandos está no `.cpp`.

Só o `BleConfigServer` conhece os bytes: ele converte o pacote em
`AutoStrategy` (`Lado`, `Distancia`, `armar`). Valor desconhecido cai no
neutro: sem lado e distância média.

O rádio vive só enquanto o robô escolhe a estratégia. Quando o pacote chega,
o `AutoMode` dá 500 ms para a resposta sair e desliga o BLE antes da largada.

## Duas tasks: Bluedroid e loop()

Os callbacks do BLE rodam na task do Bluedroid, não na do `loop()`. Por isso:

- Comandos que mexem em hardware (testar macro, testar motor, armar) só
  levantam uma flag; o `BenchPanel` aplica no `loop()`.
- A exceção é ciclar a polaridade: ela só mexe em NVS/RAM, nunca em
  GPIO/PWM, e o app precisa do número novo na resposta do próprio WRITE.
- O JSON de sensores é escrito no `loop()` e lido pela task do Bluedroid.
  `String` não é thread-safe, então a leitura copia para um buffer fixo dentro
  de uma seção crítica. Sem isso o app recebia JSON corrompido de vez em
  quando, justamente com o teste de sensor ligado.

## Readout de sensores espaçado

`getSensorStatusJSON()` é caro: monta `String` no heap e, nos robôs com
VL53L0X, faz uma leitura I2C que bloqueia até sair amostra nova (dezenas de
ms, até 500 no timeout). Chamado todo frame, ele travava o loop e o servidor
deixava de responder ao celular. O `BenchPanel` atualiza a leitura a cada
150 ms, o que basta para o painel.

## A arma abre na largada

Até a largada o robô tem que caber nas medidas. Nenhuma estratégia arma no
`init()` ou no `configure()`: quem abre é o `AutoMode`, na largada, se o site
pediu (`armar`). O Marola é a exceção consciente: a estratégia dele abre a asa
no primeiro frame de combate, em qualquer modo.

## Um perfil por robô, sem `#if` espalhado

Cada robô tem uma pasta em `src/robots/<robo>/`:

- `Hardware.hpp`: a máquina (pinos, motores, servos, sensores).
- `Macros.hpp`: a tática (aberturas, tabelas indexadas pelo id do site, o
  JSON que o painel lê).
- `Profile.hpp`: junta os dois e dá o nome.
- `<Robo>Auto.*`: a estratégia; `SensorTest.cpp`: o firmware de bancada dos
  sensores.

O único lugar com `#if ROBOT_*` é o `Config.hpp`, que escolhe o perfil.
Diferenças entre robôs viram capacidades declaradas no perfil
(`PIN_SENSOR_POWER = -1` para quem não tem o transistor, `DISTANCIA_*_PCT = 100`
para quem não escala a abertura), nunca `#if` no código comum.

## Injeção por construtor

`Drive`, `WeaponSystem` e `StatusLed` são globais no `main` e entram por
construtor no `AutoMode`, no `RCMode`, no `BenchPanel` e nas estratégias,
que guardam referências. Como tudo é global e vive até o reset, capturar
`this` nos callbacks do BLE é seguro.

## Polaridade dos motores ciclável

Fio de motor trocado ou lado invertido se corrige sem reflash: o botão
POLARIDADE no site (AUTO) ou Start segurado por 700 ms (RC) avança para a
próxima das 8 combinações, salva em NVS. O teste de motor do painel toca
frente, ré, pivô à direita e pivô à esquerda, nessa ordem: os dois primeiros
mostram motor invertido, os dois últimos mostram lado trocado.

## Nomes

A máquina fala inglês (hardware, serviços, modos, `main`, pinos); a tática
fala português (buscas, macros, limiares, `_ultimoLado`, o pacote do site).
Um idioma por nome. Comentários e logs em português.
