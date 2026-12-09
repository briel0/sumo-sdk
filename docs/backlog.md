# Backlog do sumo-sdk

Tudo o que falta fazer, em ordem de prioridade dentro de cada seção. Começa pelos bugs conhecidos, depois o que precisa acontecer antes da passagem de bastão, e por fim as ideias trazidas dos outros robôs da equipe.

**Como usar:** pegou um item, abra uma branch com o id no nome (`fix/b1-reconexao-controle`) e atualize o status aqui no mesmo PR. Item feito sai da lista e fica no histórico do git; item descartado vai para "O que não fazer", com o motivo.

**Status:** `a fazer` · `em andamento` · `esperando teste` (código pronto, falta o robô) · `decidir` (precisa de uma decisão antes de codar)

**Custo:** P = pequeno (até meio dia) · M = médio (alguns dias) · G = grande

---

## Bugs conhecidos

### B1. Controle que cai não reconecta sem reiniciar o robô

**Status:** a fazer · **Custo:** P · **Robôs:** todos no RC · **Arquivo:** `core/hardware/Receiver.cpp`

O primeiro controle que conecta põe o `_pairingMode` em `false`, e nada volta esse valor para `true` enquanto o robô estiver ligado. Se o controle cair no meio da luta (sinal, bateria, desligamento por inatividade esperando a chamada), quando ele volta é tratado como "segundo controle" e derrubado. O robô fica parado no failsafe até alguém reiniciá-lo.

Quando o robô reinicia ("bate desliga"), o problema não aparece: o boot abre o pareamento de novo.

Veio do commit `dd77e92` (julho de 2026), que tirou o MAC salvo na NVS e, junto, a comparação que deixava o mesmo controle voltar.

**Correção:** guardar o MAC do controle aceito só na RAM da sessão e aceitar de volta esse mesmo MAC. Nada de NVS, que foi o que o commit de julho quis evitar.

**Teste de confirmação (1 minuto):** com o RC gravado e o serial aberto, conectar o controle, desligá-lo segurando o PS por ~10 s e ligar de novo. Se aparecer `Segundo controle rejeitado`, o bug está confirmado.

### B2. Depois de "bate desliga", o controle pode precisar ser pareado de novo

**Status:** decidir · **Custo:** P · **Robôs:** todos no RC · **Arquivo:** `core/hardware/Receiver.cpp`

No boot, o `Receiver::init()` chama `BP32.forgetBluetoothKeys()`, que apaga a chave de pareamento guardada no robô. Alguns controles (principalmente PS4/PS5) não reconectam só com o Home quando o robô esqueceu a chave, e exigem o combo de pareamento (Share/Create + PS). Numa luta, isso custa segundos.

**Decidir:** perguntar ao piloto como ele reconecta depois de um reinício. Se precisar do combo, avaliar manter as chaves e usar o filtro por MAC do item I25 para não aceitar controle errado.

### B3. Caipora nunca gira sem alvo

**Status:** decidir · **Custo:** P · **Robôs:** Caipora · **Arquivo:** `robots/caipora/auto.cpp`

Nas buscas do Caipora, o `spin(_ultimoLado, 50)` é sobrescrito na linha seguinte pelo `setSpeed(_velSemAlvo)`. Sem alvo à vista, o robô só anda, nunca gira.

**Decidir:** é bug ou é o comportamento que o piloto quer? Se for bug, a correção é uma linha, mas muda o comportamento e precisa de teste no dohyo.

### B4. Curvinha direita do Arruela parece começar para o lado errado

**Status:** decidir · **Custo:** P · **Robôs:** Arruela · **Arquivo:** `robots/arruela/macros.hpp`

A `MACRO_CURVINHA_DIREITA` começa com `{-100, 100, 70}`, igual à esquerda. Pelo padrão das outras macros espelhadas (o curvão espelha certinho), deveria começar com `{100, -100, 70}`.

**Decidir:** testar a curvinha para a direita no robô. Se ela começa girando para a esquerda, é erro de cópia.

---

## Antes da passagem de bastão

### E1. Tirar o repositório e o site da conta pessoal

**Status:** a fazer · **Custo:** P · **Quem:** só o briel0 consegue

Hoje o repo está em `briel0/sumo-sdk`, o painel em `briel0.github.io/sumo-sdk`, e o `CODEOWNERS` tem só `@briel0`. Se ele sair, ninguém aprova merge e o site sai do ar junto com a conta.

- Transferir o repo para a organização Tamandutech (o endereço do site muda: avisar a equipe).
- Pôr pelo menos mais uma pessoa como admin e no `CODEOWNERS`.

### E2. Testar a main nos robôs e marcar uma versão boa

**Status:** a fazer · **Custo:** M

Nada da refatoração (PR #2), da mistura do Briga, dos ajustes de roda, da tabela de botões e das tabelas de aberturas/buscas (PR #4) rodou num robô ainda. Os testes no PC provam que o código novo faz o mesmo que o antigo, mas não substituem o dohyo.

- Testar AUTO e RC de cada robô.
- Criar a tag `v1.0-testado` e um Release no GitHub com o `.bin` de cada robô, para a equipe ter um firmware de emergência que se grava sem compilar.

### E3. Números originais de RC do Smoker e do Marola

**Status:** a fazer · **Custo:** P · **Arquivo:** `robots/<robo>/rc.hpp` · **Depende de:** teste com o piloto

Hoje todos os robôs usam os números do Briga. Os códigos originais usavam:

| Robô | Giro parado | Ajustes de roda |
|---|---|---|
| Smoker (Giovanni) | 47% (120/255) | direita na ré 90% |
| Marola (Diassmh) | 100% (255) | esquerda 80% na frente e 60% na ré |

Muda o comportamento: em PR próprio, testado com o piloto. Se o robô puxar para o lado contrário, a "esquerda" do código original não é a nossa: troque os ajustes de roda.

### E4. Documentar o que não está no código

**Status:** a fazer · **Custo:** M · **Quem:** quem conhece o hardware

- Fiação de cada robô: foto, pinagem, ponte H, qual motor é qual.
- Como recuperar um robô: gravar com o `esptool` sem PlatformIO, apagar a NVS (onde fica a polaridade dos motores), o que fazer se o ESP32 não aparece na porta.
- Números calibrados de hoje e o que já foi testado e descartado em cada robô.

### E5. Guia para agentes de IA (`AGENTS.md`)

**Status:** a fazer · **Custo:** P

O que vale sempre: estrutura `core/` + `robots/`, idioma dos nomes (máquina em inglês, tática em português), regras do build no Windows, e o apontamento para as skills em `.claude/skills/` (para agentes que não as leem sozinhos).

### E6. Skills restantes

**Status:** a fazer · **Custo:** P cada

Já existem: `nova-abertura`, `nova-busca`, `calibrar`, `compilar`, `mandar-pra-main`. Faltam:
- `refatorar-sem-mudar`: teste de equivalência no PC, comparação de tamanho do binário, comportamento sempre em commit separado.
- `novo-robo`: pasta `robots/<robo>/`, os 3 envs no `platformio.ini` e na matriz do CI.
- `portar-de-outro-robo`: onde está cada código, conversões de escala (0-255 para 0-100, `PS4Controller` para Bluepad32).

### E7. Exigir CI verde para o merge na main

**Status:** a fazer · **Custo:** P · **Quem:** admin do repo

A regra da `main` exige aprovação, mas não exige o build do CI. Hoje dá para fazer merge com build vermelho.

### E8. Cópia de segurança do framework do Bluepad32

**Status:** a fazer · **Custo:** P

O RC usa um framework de terceiro (`maxgerhardt/pio-framework-bluepad32`), já travado num commit no `platformio.ini`. O risco é o repositório sumir, e aí o RC para de compilar em qualquer máquina nova e no CI. Risco baixo.

Solução leve: baixar o framework nessa versão como `.zip`, anexar num Release do `sumo-sdk` e apontar o `platform_packages` para ele. Não vale podar o framework: o Bluepad32 vem pré-compilado, recompilar exige o ambiente do ESP-IDF e ninguém conseguiria manter, para economizar espaço que não está faltando.

### E9. Espelho automático nas aberturas

**Status:** a fazer · **Custo:** P · **Arquivos:** `core/services/MotionPlayer.*`, `core/modes/AutoMode.cpp`

Opção `ESPELHAR` na coluna da direita do `ABERTURAS`: o firmware toca a macro da esquerda com as rodas trocadas. Escrever uma macro só por abertura elimina erros de cópia como o B4. Opcional por linha, porque algumas aberturas podem ser assimétricas de propósito.

### E10. Motores: slow decay e slew

**Status:** decidir · **Custo:** M · **Branches:** `feat/drive-slow-decay` (3abd0bf), `wip/drive-slew` (8e3cd1a)

Adiados em dezembro de 2026. Ou alguém assume com o roteiro abaixo, ou as branches são apagadas para não confundir quem chega.

Roteiro: slow decay primeiro, sozinho e com recalibração; depois o slew, testando `DRIVE_RAMP_MS` em 0, 10-15 e 30, ou rampa só na inversão. O wip do slew também muda o servo do Caipora RC (pino 26, 15/110).

### E11. Intervalo do ToF do Caipora

**Status:** decidir · **Custo:** P · **Arquivo:** `robots/caipora/auto.hpp`

Um experimento de setembro, nunca commitado, usava `INTERVALO_TOF_MS = 100` no Caipora. A main usa 25. Se alguém lembrar por que 100 foi testado, vale retomar.

---

## Ideias dos outros robôs

Levantamento do que vale trazer dos códigos dos outros robôs da Tamandutech, ordenado pelo retorno sobre o custo. Os primeiros itens melhoram a luta de vários robôs com pouco código; os últimos são caros ou têm ganho incerto. As fontes estão no fim do documento.

**Pacotes sugeridos:**
- **Pacote da linha:** I1 e I2 juntos (I12 depois).
- **Pacote do RC:** I4, I5 e I10 na pilotagem; B1, I25, I26 e I27 na conexão do controle.
- **Pacote da aceleração:** I3 e I7, que compartilham a ideia de rampa e podem ser calibrados junto com o I9.

### I1. Linha por queda relativa e histerese

**Status:** a fazer · **Origem:** Fuego (`DetectorLinha`, em `sensor_task.hpp`) · **Custo:** P · **Robôs:** Arruela, Smoker, Marola

Hoje a linha é detectada quando a leitura analógica cruza um limiar fixo. O problema aparece quando o robô passa rápido pela borda: o QRE começa a cair, mas o robô sai da faixa branca antes de a leitura chegar ao limiar, e a linha passa despercebida. O Fuego resolve isso com uma segunda regra. Cada sensor mantém uma média lenta do próprio preto (~77 ms), que só é atualizada fora da linha. Se a leitura cair um valor fixo (300) abaixo dessa média, já conta como linha, mesmo sem cruzar o limiar.

A saída da linha tem histerese: a leitura precisa subir um pouco além do ponto de entrada para a linha "sumir". Isso evita que a detecção fique piscando na transição. De quebra, a média do preto se adapta sozinha a dohyos diferentes, e o limiar fixo vira só uma rede de segurança.

### I2. Recuo diferente para uma ou duas linhas

**Status:** a fazer · **Origem:** Fuego (Retorno) e Briga (`iniciarRecuperacaoLinha`) · **Custo:** P · **Robôs:** todos com sensor de linha

- **Um sensor vê a linha:** o robô está chegando de lado na borda. Recua pouco e gira bastante para o lado oposto ao da linha.
- **Os dois sensores veem:** o robô está de frente para a borda. Recua mais e, como não há lado óbvio, gira para o lado contrário ao último em que viu o adversário.

Os dois robôs chegaram de forma independente à mesma solução, o que é um bom sinal. No Fuego são quatro tempos configuráveis (recuo e giro, lateral e frontal).

### I3. Ataque progressivo

**Status:** a fazer · **Origem:** Arruela do Frigo (`procura_padrao`), Briga (`buscaOfensiva`) e Tsunami (estratégia "y") · **Custo:** P · **Robôs:** todos

Em vez de ir a 100% assim que vê o adversário, o robô começa mais fraco e acelera. No Arruela do Frigo, ao ver de frente, ele freia e sobe de ~25% a 100% em uns 100 ms. No Briga, fica 500 ms a ~27% e depois vai a 100%. Isso reduz a patinação no primeiro contato e ajuda a encaixar a frente sob o adversário antes de empurrar.

Os dois também corrigem a mira durante o ataque. No Arruela, se um sensor lateral vê junto com o frontal, a roda daquele lado cai para quase zero, numa curva forte para centralizar. No Briga, a diagonal faz uma curva de 300 ms (uma roda a 100%, outra a 50%). Três robôs fazem isso, então é a ideia mais confirmada da lista. A mudança fica localizada no ataque das estratégias.

### I4. Aceleração progressiva no gatilho do RC

**Status:** a fazer · **Origem:** Arruela do Frigo (`behavior_forward`) · **Custo:** P · **Robôs:** todos no RC

No RC do Frigo, apertar o gatilho até o fim não manda 100% na hora. A velocidade parte de 1/8 do valor do gatilho e sobe ~1 ponto de PWM por milissegundo até chegar nele, ou seja, uns 200 ms para chegar ao máximo. Ao soltar, o contador zera.

É o equivalente, no RC, do ataque progressivo e do frentão progressivo: o piloto pode "pisar fundo" sem fazer as rodas patinarem. É diferente do slew (E10): só vale para o gatilho, não mexe nas macros nem no AUTO, e o X continua sendo 100% imediato.

### I5. Botão de modo no RC

**Status:** a fazer · **Origem:** Vampeta, Fuego e Marola (limitador); Arruela do Frigo (freio ou roda livre) · **Custo:** P · **Robôs:** todos no RC

Nos três primeiros, um botão alterna a velocidade máxima entre 100% e ~70% (180 de 255). Serve para manobras finas, como alinhar com o adversário, contornar a borda ou pilotar num dohyo escorregadio, sem precisar dosar o gatilho.

No Arruela do Frigo, o botão alterna o que acontece ao **soltar** os comandos: no modo "cuidadoso" o robô freia, no "normal" fica em roda livre e desliza.

Com a tabela `RC_MACROS`, é preciso escolher um botão que esteja `SEM_MACRO` em todos os robôs, ou tornar o modo uma opção por robô no `rc.hpp`.

### I6. Calibração no teste de sensor

**Status:** a fazer · **Origem:** Fuego · **Custo:** P · **Robôs:** todos

Enquanto o teste de sensor está rodando, o firmware guarda o menor e o maior valor lido por cada sensor analógico. Basta passar o robô pelo preto e pelo branco que ele sugere o limiar no meio dos dois. Se a diferença for pequena demais, avisa "sem contraste", o que indica sensor alto demais, sujo ou com defeito.

No sumo-sdk isso entraria no `BenchPanel`, mostrado no site junto com a leitura atual. Ajustar o limiar no dohyo da competição passa a levar um minuto, e o I1 fica ainda mais confiável.

### I7. Frentão progressivo

**Status:** a fazer · **Origem:** Arruela do Frigo (frentão e frentinha) e Briga (abertura "f") · **Custo:** P · **Robôs:** todos

Uma abertura em que a velocidade sobe em rampa de ~19% a 100% em 70 a 170 ms, em vez de saltar direto para 100%. Isso evita que as rodas patinem na largada. O Arruela tem duas versões, o frentão (rampa mais lenta) e a frentinha (mais rápida). O Marola já tem um `FRENTAO PROGRESSIVO`.

É uma macro nova e uma linha no `ABERTURAS` (skill `nova-abertura`).

### I8. Finalização por tempo

**Status:** a fazer · **Origem:** Fuego · **Custo:** P · **Robôs:** todos

Depois de N segundos de luta (sugestão do Fuego: 4 s), estratégias passivas, como a defensiva e as buscas lentas, passam de vez para a busca ofensiva. Isso evita que dois robôs defensivos fiquem se esperando até o fim, e que o round termine empatado ou com advertência por passividade. Seria um parâmetro opcional da estratégia, configurável pelo site.

### I9. Teste de motor lento (PWM mínimo)

**Status:** a fazer · **Origem:** Arruela do Frigo (`test_engine_slow`) · **Custo:** P · **Robôs:** todos

O teste roda os motores em velocidades cada vez menores (50%, 25%, 12%, 6%, ...), 3 s cada, nos quatro sentidos. Mostra a partir de que valor cada motor realmente começa a girar e se os dois lados giram igual em baixa velocidade.

Esse número importa para tudo que anda devagar: buscas lentas, aberturas de espera, o início do ataque progressivo e a calibração do slow decay (E10). Seria mais um teste no `BenchPanel`.

### I10. Atalhos de RC: diagonal e fuga de ré

**Status:** a fazer · **Origem:** Arruela do Frigo (`special_diagonal`, `behavior_escape`) · **Custo:** P · **Robôs:** todos no RC

- **Diagonal:** um giro rápido de 32 ms para um lado e depois frente a 100% enquanto o botão estiver segurado. Serve para sair da linha de ataque e acertar o adversário de lado com um só gesto.
- **Fuga:** ré a 100%, com o analógico esquerdo escolhendo o lado.

A parte "uma vez" já cabe como macro num botão livre do `RC_MACROS`. A parte "enquanto segurar" precisa de código no `RCMode`. Valem como teste com o piloto, porque mudam o "vocabulário" do controle.

### I11. Log de luta pelo site

**Status:** a fazer · **Origem:** Briga ("BT debug") · **Custo:** M · **Robôs:** todos

O Briga grava cada evento da luta com o tempo: troca de estado, comando dos motores e fugas de linha numeradas. O painel web consulta esses eventos pelo BLE, mostra numa tabela filtrável e exporta em CSV. No modo debug, o IR 3 trava os motores, mas mantém a conexão e o histórico, para dar tempo de baixar tudo antes de reiniciar.

Esse item muda a forma de calibrar: os ajustes passam a ser feitos com base no que aconteceu, e não no que achamos que aconteceu. Cabe no `BleConfigServer`, que já fala com o site.

### I12. Fuga da linha como máquina de estados

**Status:** a fazer · **Origem:** Briga (`atualizarRecuperacaoLinha`) · **Custo:** M · **Robôs:** todos com sensor de linha

O Briga trata a fuga da linha como uma máquina de estados (recuando, girando para dentro, etc.), com duas proteções:
- **Cancelamento:** se o sensor frontal vê o adversário no meio da fuga, a fuga é cancelada, porque o robô está empurrando, não caindo.
- **Tempo máximo:** se a fuga não terminar no limite, o robô para e registra um erro, em vez de ficar girando sem fim.

Refina o I1 e o I2 e resolve o caso clássico de o robô largar o adversário só porque encostou na linha durante o empurrão.

### I13. Aberturas novas

**Status:** a fazer · **Origem:** Briga, Marola e Arruela do Frigo · **Custo:** P cada · **Robôs:** todos

- **Aquele lá (Briga):** gira 60 ms, avança 110 ms e gira de volta 150 ms, para sair da linha de ataque e pegar o adversário de lado. O Marola já tem.
- **Ladinho (Arruela):** uma curva bem fechada, com a roda de dentro a ~1%.
- **Curvinha e Curvão (Arruela):** com tempos já ajustados.
- **Costas:** começa de costas para o adversário. O Marola já tem.
- **Desempate** e **Diagonal (Marola).**

Cada uma é uma macro e uma linha no `ABERTURAS` (skill `nova-abertura`). O custo real é testar no dohyo, porque os tempos de um robô não valem para outro.

### I14. LEDs mostrando os sensores

**Status:** a fazer · **Origem:** Tsunami (`indicarSensores`) e Fuego · **Custo:** P · **Robôs:** os que têm LEDs

Durante a seleção de estratégia e o teste de sensor, cada LED acende quando o sensor correspondente vê algo. Dá para conferir num relance, antes da luta, que todos os sensores estão funcionando, sem abrir o site.

### I15. Antecedência e relaxamento da arma

**Status:** a fazer · **Origem:** Fuego · **Custo:** P · **Robôs:** Caipora, Marola, Smoker

- **Antecedência:** a arma pode abrir um tempo configurável antes de a macro mover os motores. Com 0, tudo é simultâneo.
- **Relaxamento:** depois de chegar ao ângulo, o sinal do servo é desligado e ele fica sem torque. Poupa bateria e evita aquecimento. Só é seguro onde a arma se mantém na posição sem força, o que precisa ser conferido em cada robô.

### I16. Parâmetros na NVS editáveis pelo site

**Status:** a fazer · **Origem:** Fuego · **Custo:** M · **Robôs:** todos

Pinos, limiares, ângulos do servo, tempos de recuo e coeficientes do RC ficam numa tabela. Cada item tem nome, ponteiro para a variável, chave na NVS, mínimo e máximo. O valor no código é o padrão, e um valor salvo pelo site passa a valer no lugar dele, sem regravar o firmware.

Combina com o I6: a calibração sugere o limiar, e um botão salva na NVS.

### I17. Gravador de luta completo

**Status:** a fazer · **Origem:** Fuego · **Custo:** G · **Robôs:** todos

A versão completa do I11:
- **Gravação:** os primeiros 30 s de luta a 100 Hz (sensores, PWM dos motores, estado e eventos) ficam na RAM.
- **Salvamento:** só depois do IR 3, já com os motores travados, a luta vai para um de 5 slots na partição `spiffs`. Não dá para gravar na flash durante a luta, porque isso trava os dois núcleos.
- **Exportação:** uma ferramenta no PC exporta os rounds em CSV.

Vale depois que o I11 provar que os dados são úteis. A nossa tabela de partições (`huge_app.csv`) também tem a `spiffs`.

### I18. Desengate em "S" depois do LDR

**Status:** a fazer · **Origem:** Fuego · **Custo:** P · **Robôs:** os que têm LDR

Quando o LDR detecta o adversário em cima da rampa, o robô ataca a 100%. Quando para de ver, o robô faz um "S" (curva para um lado por 50 ms e para o outro por 100 ms) para se soltar e voltar a buscar, em vez de empurrar o nada até a borda.

### I19. Busca Linha

**Status:** a fazer · **Origem:** Fuego · **Custo:** M · **Robôs:** todos

O robô anda em cruzeiro (~55%) até tocar a linha. A cada 4 s sem tocar a linha, dá uma arrancada curta a 100%. Depois de 7 s sem tocar, entra em "carga total" até o fim. Varre o dohyo de forma previsível e termina agressivo. O ganho só fica claro contra adversários reais.

### I20. Buscas alternativas: pulsada, zigue-zague e "corna"

**Status:** a fazer · **Origem:** Fuego, Tsunami e Briga · **Custo:** P–M · **Robôs:** todos

- **Pulsada (Fuego):** avança em pulsos curtos com pausas.
- **Zigue-zague (Tsunami, modo quebrado):** alterna curvas para cobrir mais área.
- **Corna (Briga):** gira para o último lado em que viu o adversário e, depois de um tempo sem achar nada, avança devagar para mudar de posição.

Cada uma é barata (skill `nova-busca`), mas o ganho depende do adversário.

### I21. Aberturas de espera (tocaias)

**Status:** a fazer · **Origem:** Arruela do Frigo (Defesa, Preciso, Tranquilo) e Tsunami (g, x, z) · **Custo:** M · **Robôs:** todos

Em vez de atacar na largada, o robô espera o adversário se aproximar. No Arruela do Frigo, ele avança muito devagar por um tempo fixo, girando no lugar para o lado de qualquer sensor lateral que vir algo. As três versões mudam só a velocidade e a duração (Defesa a ~6% por 256 ms, Preciso a ~25% por 96 ms, Tranquilo a ~50% por 192 ms, terminando com uma curvinha). Depois disso, entra na busca normal.

Funciona contra robôs agressivos, mas perde para outros defensivos (ver I8). Com o I9, dá para escolher velocidades que o motor realmente consegue manter.

### I22. Modo furtivo

**Status:** a fazer · **Origem:** Tsunami, Fuego e Arruela do Frigo · **Custo:** M · **Robôs:** Smoker (tem TSSP); Arruela, se a placa tiver os receptores

O robô desliga os emissores dos sensores ativos (JS40F) e fica só com receptores passivos, que captam a emissão infravermelha do adversário. Robôs que usam o próprio sensor para detectar o oponente ficam "cegos" para um robô furtivo. A desvantagem é que um adversário que também não emite passa despercebido.

O `robot.hpp` do Arruela tem o transistor dos sensores (`PIN_SENSOR_POWER`), mas não declara receptores passivos. Antes de qualquer coisa, conferir se a placa atual os tem.

### I23. Editor de macros e comando avulso pelo BLE

**Status:** a fazer · **Origem:** Fuego (estratégia personalizada) e Arruela do Frigo (`debug_engine`) · **Custo:** G (M só o comando avulso) · **Robôs:** todos

No Fuego, o celular envia uma sequência de passos (velocidade esquerda, velocidade direita, tempo). O robô executa para testar e, se ficou boa, salva como abertura nova na NVS. O Arruela do Frigo tem a versão mínima: um único comando de motor com duração.

Ajustar uma macro no dohyo deixa de exigir recompilar. A versão mínima é um bom primeiro passo; a completa vale depois do I16.

### I24. AUTO e RC num firmware só

**Status:** decidir (hipótese) · **Origem:** Fuego e Arruela do Frigo, com pareamento do Vampeta · **Custo:** G · **Robôs:** todos

Dois robôs da equipe já rodam AUTO e RC no mesmo firmware: o Fuego escolhe o modo por uma senha no controle IR, e o Arruela do Frigo por um menu no Bluetooth serial no boot. Os dois usam uma biblioteca de PS4 sobre o Bluedroid. O sumo-sdk separou os firmwares porque o Bluepad32 (BTstack) conflita com o Bluedroid do BLE do site (ver `docs/decisoes.md`).

Trocar a biblioteca do controle poderia reunificar tudo, mas os dois usam Bluetooth clássico, e nós usamos BLE no site. Precisa de um protótipo antes de qualquer compromisso.

### I25. Cada robô aceita só o seu controle

**Status:** a fazer · **Origem:** Vampeta (o controle guarda o MAC do robô) · **Custo:** P · **Robôs:** todos no RC · **Arquivos:** `core/hardware/Receiver.cpp`, `robots/<robo>/rc.hpp`

Hoje o robô aceita o primeiro controle que aparecer. Numa competição, com dezenas de controles ligados, alguém pode parear com o robô errado. Um `CONTROLE_MAC` opcional no `rc.hpp` faz o robô ignorar qualquer outro controle; vazio, continua como hoje. Combina com o B1 e o B2.

### I26. Parar de procurar controles depois de parear

**Status:** a fazer · **Custo:** P · **Robôs:** todos no RC · **Arquivo:** `core/hardware/Receiver.cpp`

`BP32.enableNewBluetoothConnections(false)` depois que o controle conecta: o rádio para de procurar outros aparelhos, o que reduz a disputa com o controle. Pode melhorar a latência um pouco; medir antes de afirmar. Precisa religar a busca se o controle cair (ver B1).

### I27. Desligar o "mouse virtual" do controle de PS4/PS5

**Status:** a fazer · **Custo:** P · **Robôs:** todos no RC · **Arquivo:** `core/hardware/Receiver.cpp`

O touchpad do controle de PS4/PS5 pode aparecer no Bluepad32 como um segundo aparelho (um mouse), que a trava atual rejeita como "segundo controle". `BP32.enableVirtualDevice(false)` desliga isso.

---

## O que não fazer

- **Podar o framework do Bluepad32:** vem pré-compilado; recompilar exige o ambiente do ESP-IDF e ninguém conseguiria manter, para economizar espaço que não está faltando (ver E8).
- **Woodpecker e slow search do Tsunami e do Smoker:** têm bug (o caso 6 da slow search volta para o 5; a condição de soma de sensores `>= 4` nunca é verdadeira). O próprio Giovanni as marcou como "esquisitas" no README.
- **Bandeira do Briga:** nenhum robô nosso tem.
- **Freio do Vampeta:** zera as duas entradas da ponte H, o que deixa o motor solto em vez de frear. O nosso `Drive` já freia de verdade.
- **Macros do Vampeta:** estão definidas, mas nenhum botão as chama. As versões com botão estão no Arruela do Frigo (I13).
- **Sensor de distância VL53L0X do Arruela do Frigo:** está todo comentado no código e nunca chegou a ser usado.
- **Estrutura dos outros projetos:** headers com variáveis globais, `delay()` dentro das buscas, tasks presas a núcleos com prioridades ajustadas à mão (o Fuego documenta resets por watchdog causados por isso), `#error` para pinos não definidos. O `robot.hpp` por robô já resolve.

## Já feito (não precisa trazer)

- **IR 3 no RC:** o firmware RC lê o receptor IR e reinicia no comando de parada, como o Marola.
- **Failsafe ao desconectar:** quando o controle cai, o `Receiver` zera as entradas, como no Fuego e no Arruela do Frigo.
- **Mistura de pilotagem do Briga:** na main desde o PR #2, com os ajustes de roda por sentido no PR #4.
- **Botões do RC configuráveis por robô:** tabela `RC_MACROS` no `rc.hpp` (PR #4).
- **RC abre a arma sozinho no primeiro comando (Marola):** com o auto-desarme livre, o primeiro movimento ou macro abre a arma em todos os robôs com arma.
- **Recolher a arma no R3** e **busca girando para o último lado visto** (Arruela do Frigo, Briga).

## Fontes

| Robô | Onde está | Observação |
|---|---|---|
| Fuego | `g06rossi/fuego` | O firmware mais completo da equipe. A lógica de luta foi portada do perfil Fumacinha do sumo-sdk e depois evoluiu. Tem um `CLAUDE.md` que descreve tudo. |
| Arruela (Frigo) | `GabrielFrigo4/TT_MiniSumo_Arruela` | Origem do Vampeta. Tem AUTO, RC e um modo de depuração no mesmo firmware. Versões v0.9 a v1.1 em branches. |
| Smoker (Giovanni) | `g06rossi/smoker` | Origem do Tsunami ("todo mundo é Smoker-based"). |
| Tsunami | Compactado, fora do GitHub | Derivado do Smoker do Giovanni. |
| Briga | `Diassmh/Briga` | Versões V2, Pinhão V2 e "BT debug" (com painel web). |
| Marola | `Diassmh/Marola` | Marola Auto RCX. |
| Vampeta | `briel0/TT_Vampeta` | Fork só do RC do Arruela do Frigo. |
| Arruela (Tamandutech) | `Tamandutech/Arruela_Sumo` | Repositório vazio. |
| Fuego 2024, FumacinhaModular, smoker-rc | GitHub / pastas locais | Versões antigas ou derivadas do sumo-sdk. Nada novo. |
