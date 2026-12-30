# Fuego — calibração do giro e do andar

Guia de bancada e de dohyo para as duas buscas do AUTO do Fuego: **Giro por Ângulo** e **Andar por Distância**. Os números ficam no site, nos grupos "Giro" e "Andar". O site mostra a faixa de cada um embaixo do campo, recusa valor fora dela e marca `ALTERADO` quando o salvo na NVS difere do padrão do código.

## Antes de tudo (vale para as duas)

1. **Giroscópio responde:** grave o `fuego_sensores` (`make sensores-fuego`). A varredura tem que mostrar **0x19 e 0x69**, os endereços do `robot.hpp` (o SDO do Fuego está em nível alto). Só 0x19 quer dizer que o giroscópio está em modo SPI (o pino PS do chip está em GND); veja os resistores marcados IIC na placa. Se aparecerem outros endereços (0x18/0x68, SDO no GND), o teste avisa: troque `IMU_ACCEL_ADDR` e `IMU_GYRO_ADDR` no `robot.hpp`, senão o AUTO não acha o sensor.
2. **Zero e ruído:** no mesmo teste, a etapa de repouso mostra o desvio do zero do eixo Z. O desvio padrão parado deve ficar bem abaixo de 1 dps.
3. **Sinal do Z:** grave o AUTO (`make fuego`) e conecte pelo site. Na leitura de sensores, gire o robô à mão no **anti-horário** (visto de cima): "Giro Z (dps)" tem que ficar **positivo**. Se ficar negativo, troque `IMU_INVERTIDO` para `true` em `robots/fuego/robot.hpp` e grave de novo. Com o sinal trocado, o giro foge do alvo até o tempo máximo, e o andar corrige para o lado errado.
4. **Polaridade dos motores:** use o teste de motor do site. Roda girando ao contrário se corrige pela polaridade no site, não trocando pino.
5. **Marcas no dohyo:** uma linha de referência para o ângulo e uma régua (ou fita marcada) para a distância. O que vale é o que o chão mostra.

### Rotina de cada tentativa

1. Robô no lugar, **parado**.
2. No site: escolha a busca, abertura "Sem Saque", e envie. O robô calibra o zero por 2 s nesse momento, então não toque nele.
3. Ready e largada pelo controle IR.
4. Ele executa, freia e fica parado. Meça.
5. Stop pelo IR (reinicia), ajuste o número no site, repita.

Se o cabo USB estiver ligado, cada tentativa deixa uma linha `[FUEGO]` no serial (ângulo ou rumo no momento da freada e o tempo).

---

## Testes pelo site (sem IR e sem cabo)

Na aba **Bancada**, em "Testes do Robô", os botões **Teste Giro** e **Teste Distância** rodam os mesmos movimentos das duas buscas, com o Bluetooth ligado. Os números continuam na aba de ajustes.

1. Robô no chão, parado, e toque no botão. Ele calibra o zero por 2 s e se move.
2. Tocar de novo no mesmo botão freia na hora. O botão só responde depois da calibração.
3. Ao terminar, aparece uma linha na tabela com o resultado e os parâmetros usados. **Copiar** leva a tabela para a área de transferência.

| Coluna | O que é |
|---|---|
| vel. freada | velocidade de giro no instante da freada, em graus/s |
| ang. freada / rumo freada | ângulo medido no instante da freada |
| ang. final / rumo final | ângulo 500 ms depois, com o robô assentado |
| ms | duração do movimento até a freada |

A diferença entre o ângulo final e o da freada é quanto o robô escorregou. Se o final bate com o alvo mas o chão mostra outra coisa, o problema é a medida do giroscópio.

A tabela não é gravada: some ao recarregar a página ou quando o robô reinicia.

---

## Giro por Ângulo

Gira no próprio eixo até o ângulo alvo e freia. A cada leitura do giroscópio (500 µs):

```
erro       = ângulo alvo − ângulo já girado
saída      = erro × Kp ÷ 10 − velocidade de giro × Kd ÷ 1000
velocidade = |saída|, presa entre a mínima e a máxima
saída contrária ao erro → inverte os motores para frear (sem a mínima)
|erro| ≤ tolerância    → freia e termina
passou do tempo máximo → freia e termina
```

Se passar do alvo, o erro troca de sinal e ele volta sozinho (devagar, na velocidade mínima).

### Parâmetros (grupo "Giro")

| Parâmetro | Padrão | Faixa | O que faz |
|---|---|---|---|
| Ângulo alvo (graus) | 90 | −1080 a 1080 | Quanto girar. Positivo = anti-horário visto de cima, negativo = horário. Não é calibração: é o que você quer medir. |
| Kp (décimos de % por grau) | 12 | 1 a 200 | Onde ele começa a desacelerar. 12 = 1,2% de motor por grau que falta. |
| Kd (milésimos de % por grau/s) | 175 | 0 a 500 | Freia antes quanto mais rápido estiver girando. 60 = 6% a menos a cada 100 °/s. 0 desliga. |
| Velocidade máxima (%) | 100 | 0 a 100 | Teto do motor, usado longe do alvo. |
| Velocidade mínima (%) | 30 | 0 a 100 | Piso do motor, usado perto do alvo. Abaixo dele o robô não vence o atrito. |
| Tolerância (graus) | 2 | 0 a 45 | Folga para considerar que chegou. Ao entrar nela, freia. |
| Tempo máximo (ms) | 3000 | 500 a 10000 | Segurança: freia mesmo sem chegar. |

Se a mínima ficar maior que a máxima, vale a máxima.

**Como Kp, Kd e as velocidades se combinam (com os padrões):**

- a saída vale `1,2 × erro − 0,175 × velocidade de giro` (em % de motor);
- girando rápido, ela fica negativa antes do alvo e o robô freia: a 400 °/s, a uns 58°;
- indo para o alvo, o comando nunca fica abaixo de 30% nem acima de 100%.

Com Kd 0, para saber onde fica cada zona: desacelera a partir de `vel. máxima × 10 ÷ Kp` graus e chega no piso em `vel. mínima × 10 ÷ Kp` graus.

### Ordem de calibração

1. **Velocidade mínima**, com a máxima baixa (por exemplo, 40). Procure o menor valor em que o robô ainda gira devagar e sem engasgar.
   - Baixa demais: para alguns graus antes do alvo, com o motor zumbindo, até o tempo máximo.
   - Alta demais: chega rápido no fim e passa do ponto pela inércia.
2. **Kp**, com alvo de 90°.
   - Passa do alvo, ou vai e volta: baixe.
   - Demora demais no fim: suba.
3. **Velocidade máxima**, subindo aos poucos. Se começar a passar do ponto, volte ao Kp.
4. **Kd**, se para girar rápido ele passa do alvo. O padrão 175 foi calibrado com alvos de 180° e 360°; mude de 20 em 20.
   - Ainda passa do alvo: suba.
   - Para antes e termina devagar, ou treme no fim: baixe.
5. **Tolerância**, por último, só se sobrar oscilação no fim.
   - Apertada demais (0 ou 1): oscila em volta do alvo e termina pelo tempo máximo.
   - Folgada demais: para cedo, com erro visível.
6. **Tempo máximo:** só precisa ser maior que o giro mais longo que você testa.
7. Confira o resultado com **180°, 360° e −90°**. O erro costuma crescer com o ângulo e pode ser diferente em cada sentido.

### Sintomas

| O que acontece | Causa provável |
|---|---|
| Gira sem parar até o tempo máximo | Sinal do Z trocado (`IMU_INVERTIDO`) |
| Para antes do alvo, motor zumbindo | Velocidade mínima baixa demais |
| Passa do alvo e volta | Kp alto ou velocidade mínima alta |
| Oscila em volta do alvo | Tolerância apertada demais |
| Serial diz que chegou, mas o chão mostra outro ângulo | Erro do próprio giroscópio: o robô mexeu durante os 2 s de calibração, ou o módulo está inclinado na montagem |
| Não se mexe | Giroscópio não subiu no boot (veja o serial). Sem a medida, o robô não anda. |

O ângulo do serial é o do instante da freada. Depois disso o robô ainda escorrega um pouco; o ângulo final de verdade é o da marca no chão.

---

## Manter Rumo (Teste Rumo)

O robô segura a direção em que estava na largada: gire o dohyo e ele gira ao contrário. Só existe como botão no site, não como busca do AUTO.

1. Robô no **centro** do dohyo, parado.
2. Toque em **Teste Rumo** e espere os 2 s de calibração.
3. Gire o dohyo em torno do robô, sem arrastar. Ele segura para onde aponta, não onde está: fora do centro, é carregado junto.
4. Toque no botão de novo para parar.

O teste **não tem tempo máximo**. Se o celular desconectar ou o sinal do Z estiver trocado, ele pode ficar girando até ser desligado.

| Parâmetro (grupo "Rumo") | Padrão | Faixa |
|---|---|---|
| Kp (décimos de % por grau) | 20 | 1 a 200 |
| Velocidade máxima (%) | 70 | 0 a 100 |
| Velocidade mínima (%) | 25 | 0 a 100 |
| Tolerância (graus) | 2 | 0 a 45 |

Na tabela, **erro max** é o maior desvio durante o teste (quanto ele ficou atrás do dohyo) e **erro final** é o desvio na hora da parada. Para comparar dois ajustes, gire o dohyo de um jeito parecido nos dois.

| O que acontece | O que tentar |
|---|---|
| Dispara girando sem parar | Sinal do Z trocado (`IMU_INVERTIDO`) |
| Fica tremendo em volta do rumo | Baixe a velocidade mínima ou aumente a tolerância |
| Fica muito atrás do dohyo | Suba o Kp |
| Passa do rumo e volta | Baixe o Kp ou a velocidade mínima |
| Não corrige desvios pequenos, motor zumbindo | Suba a velocidade mínima |

---

## Busca Linha

Portada da Busca Linha do [g06rossi/fuego](https://github.com/g06rossi/fuego), com distâncias em cm e giros em graus. Anda reto até um sensor de linha (QRE nos GPIO 34 e 39) ver a borda, dá ré e gira para o lado oposto ao sensor que viu **primeiro**. Os 7 cm de ré contam a partir de quando os sensores saem do branco (espera no máximo 600 ms). Gira 120° se só um sensor viu e 150° se os dois viram ("Giro vendo os dois"). Só quando os dois veem no mesmo instante, ou na queda, o lado alterna, começando pelo escolhido no site; se isso acontece menos de 500 ms depois de um giro, repete o lado. Não termina sozinha.

Na leitura de sensores, **"Queda no ultimo 1s (graus)"** mostra quanto a frente abaixou, do mesmo jeito que a busca mede: serve para escolher o limiar.

**Queda:** se a frente abaixar mais que "Queda (graus)" em 200 ms, o robô faz a mesma ré e giro, mesmo sem os QRE verem a linha; como a queda não tem lado, o giro alterna. O eixo e o sinal dependem da montagem: rode o **Teste Queda** e abaixe a frente de uma vez. Se não der ré, troque o "Eixo da inclinacao"; se der ré ao **levantar** a frente, troque "Inverter o sinal". Ré à toa: suba os graus. Caiu sem reagir: baixe.

Antes de largar, confira os limiares (grupo "Linha"): na leitura de sensores, "Linha Esq" e "Linha Dir" no preto e no branco. O limiar fica entre os dois; branco é o valor **menor**.

Calibre primeiro o giro e a distância: a ré usa os números do grupo "Andar", e o giro os do grupo "Giro". Os parâmetros próprios ficam no grupo "Busca Linha". O **Teste Queda** espera **parado** e ignora os sensores de linha: só a inclinação faz dar ré e girar. Roda até tocarem no botão de novo.

## Rota desenhada (Teste Rota)

No site, em **Testes do Robô**, toque em **Desenhar rota**, marque o caminho no dohyo, dê um nome e **Guardar**. Feche o desenho, escolha a rota na lista e toque em **Teste Rota**. O robô calibra o zero parado por 2 s e percorre o desenho; para onde ele está virado nesse momento é o rumo de largada do desenho.

Cada trecho é um giro no lugar seguido de uma reta, com uma pausa entre os dois (grupo "Rota"). O giro usa o grupo "Giro" e a reta o grupo "Andar": **calibre os dois antes**. Trechos curtos (menos de 8 cm) saem imprecisos.

Linha ou queda **andando para a frente** abandonam a rota e o robô para. **De ré não há proteção**, porque os sensores são da frente.

| Coluna | O que é |
|---|---|
| fim | completa, linha, queda, giro travou, interrompido ou sem rota |
| trechos | quantos trechos terminou |
| erro de rumo | diferença entre o rumo final e o do último trecho, em graus |

### Rota como abertura do combate

Na aba **Tática**, escolha a movimentação **Rota desenhada**, a rota na lista e a busca **Busca Linha**. O atraso inicial vale antes da rota. O rumo de largada do desenho é o do robô quando a rota começa.

Depois do desenho, a busca assume. Se no meio de um trecho para a frente os QRE virem a linha, ou a frente cair, a busca assume na hora e faz a ré e o giro. Se o robô for rampado num trecho, larga o desenho e reage à rampa (grupo "Rampa"). A direção escolhida no site **não espelha** a rota (para isso há o botão Espelhar no desenho); ela só diz o lado do giro da busca.

## Rampa (Teste Rampa)

Na Busca Linha (e nos trechos da rota de abertura), se a frente **subir** mais que "Frente subiu (graus)" em 200 ms, o robô roda dois passos, segurando o rumo: "Re: PWM" por "Re: tempo" (padrão: -100% por 300 ms) e depois "Avanco: PWM" por "Avanco: tempo" (padrão: 100% por 400 ms; 0 ms pula o avanço). PWM negativo é ré. **De ré não há proteção de borda atrás.** Linha branca interrompe: faz a ré e o giro. Uma nova rampa só conta depois que os dois passos terminam. Durante a ré e o giro a rampa é ignorada. Usa o mesmo eixo e sinal da queda (grupo "Queda"): se o Teste Queda funciona, este também.

No **Teste Rampa** o robô espera parado; levante a frente de uma vez e ele se move. **Deixe espaço atrás** e à frente, porque depois da ré ele avança. A queda fica desligada no teste; a linha continua valendo. Na leitura de sensores, "Subida no ultimo 1s (graus)" ajuda a escolher o limiar.

| O que acontece | O que tentar |
|---|---|
| Reage sozinho ao sair da ré ou ao acelerar | Suba os graus |
| Levantou a frente e não reagiu | Baixe os graus |
| Reage ao **abaixar** a frente | Troque o "Inverter o sinal" do grupo "Queda" |

## Andar por Distância

No **Teste Distância**, a coluna **cm acel** é a distância estimada pelo acelerômetro, do começo até 500 ms depois da freada. É só para comparar: não controla o robô, e inclinação e vibração viram erro. A referência continua sendo a régua.

Anda para frente por um tempo calculado a partir dos cm, enquanto o giroscópio segura o rumo do começo:

```
tempo    = atraso de arrancada + distância ÷ velocidade medida
correção = desvio de rumo (graus) × Kp do rumo ÷ 10
roda esquerda = velocidade + correção
roda direita  = velocidade − correção
```

O giroscópio **não mede a distância**: ela sai só do tempo. O giroscópio só mantém o robô reto.

### Parâmetros (grupo "Andar")

| Parâmetro | Padrão | Faixa | O que faz |
|---|---|---|---|
| Distância (cm) | 30 | 1 a 200 | Quanto andar para frente. |
| Velocidade (%) | 50 | 1 a 100 | Motor nas duas rodas. |
| Velocidade medida (mm/s) | 500 | 10 a 5000 | O quanto o robô anda por segundo **nessa velocidade**, depois da arrancada. É o número principal da calibração. |
| Atraso de arrancada (ms) | 0 | 0 a 500 | O tempo "perdido" saindo do repouso, até pegar velocidade. |
| Kp do rumo (décimos de % por grau) | 30 | 0 a 200 | Força da correção de rumo. 30 = 3% por grau de desvio. **0 desliga** a correção e ele anda só por tempo. |

### Calibração da distância (dois percursos)

Faça na **velocidade (%) que você vai usar**: mudou a velocidade, calibre de novo.

1. Anote os valores atuais de velocidade medida (`v`, em mm/s) e atraso de arrancada (`t0`, em ms).
2. Mande **20 cm** e meça quanto ele andou: `m1` (em cm).
3. Mande **60 cm** e meça: `m2` (em cm).
4. Calcule:

```
t1      = t0 + 20 × 10000 ÷ v          (ms que ele ficou andando no 1º)
v_novo  = v × (m2 − m1) ÷ 40
t0_novo = t1 − m1 × 10000 ÷ v_novo     (se der negativo, use 0)
```

5. Salve `v_novo` e `t0_novo` no site e confira com uma distância intermediária (por exemplo, 40 cm).

**Exemplo:** `v = 500`, `t0 = 0`, andou 15 cm e 52 cm.
`t1 = 400` ms; `v_novo = 500 × 37 ÷ 40 = 462`; `t0_novo = 400 − 15 × 10000 ÷ 462 ≈ 75`.

Por que dois percursos: com um só, a arrancada faz os percursos curtos andarem menos que o pedido e os longos ficarem certos (ou o contrário). Os dois juntos separam a velocidade de cruzeiro do tempo de arrancada.

### Calibração do rumo

1. Comece com **Kp do rumo = 0** e mande 60 cm: veja para que lado e quanto ele puxa sozinho.
2. Volte para 30 e repita. Ele deve terminar bem mais reto.
3. Ajuste:
   - Ainda puxa para um lado: suba.
   - Anda serpenteando (corrige de um lado para o outro): baixe.

O serial mostra o "rumo ao frear" em graus: perto de 0 é reto.

### Sintomas

| O que acontece | Causa provável |
|---|---|
| Curtas andam menos que o pedido, longas certas | Atraso de arrancada baixo demais |
| Todas as distâncias erram na mesma proporção | Velocidade medida errada |
| Calibrou ontem, hoje erra | Bateria em outro nível de carga. O método por tempo não compensa a bateria: calibre com a bateria como vai estar na luta. |
| Erra depois de mudar a velocidade (%) | A calibração vale para uma velocidade só |
| Sai torto mesmo com Kp do rumo alto | Sinal do Z trocado, ou roda patinando |
| Serpenteia | Kp do rumo alto demais |

---

## RC com giroscópio

Grave com `make fuego-rc`. Ao ligar, o robô calibra o zero do giroscópio por 2 s: **deixe-o parado no chão**.

| Comando | O que faz |
|---|---|
| Gatilho, stick solto | Anda reto, segurando o rumo (de frente e de ré) |
| Gatilho e stick | O stick pede uma velocidade de giro; nenhuma roda inverte |
| Só o stick | Gira no próprio eixo na velocidade pedida |
| X | Frentão: 100% nas duas, **sem** o giroscópio |

O giro parado usa Kp, Kd e as velocidades do grupo "Giro"; a reta usa o "Kp do rumo" do grupo "Andar". A velocidade de giro com o stick no fim fica no grupo "RC". Os números são ajustados pelo site com o AUTO gravado e continuam valendo depois de gravar o RC.

| O que acontece | O que tentar |
|---|---|
| Vira um lado mais que o outro no fim do stick | O pedido passa do que o motor dá: baixe os graus/s |
| Stick um pouco empurrado gira aos trancos | Baixe a velocidade mínima do grupo "Giro" |
| Serpenteia na reta | Baixe o Kp do rumo |
| Puxa para um lado parado ou na reta | O robô mexeu na calibração: religue com ele parado |

Sem giroscópio (o serial avisa), o RC pilota como o dos outros robôs, com os números do grupo "RC sem giro".

---

## Limites que a calibração não resolve

- **Bateria:** tudo que é por tempo (o andar) muda com a carga da bateria. O giro não sofre disso, porque para pela medida do giroscópio.
- **Piso:** dohyo sujo ou com outra textura muda o atrito, o piso de velocidade do giro e a distância por tempo.
- **Medir distância com o acelerômetro não funciona:** o erro cresce com o quadrado do tempo, e meio grau de inclinação já dá vários cm por segundo. Para medir distância de verdade, o caminho é um encoder nas rodas.
