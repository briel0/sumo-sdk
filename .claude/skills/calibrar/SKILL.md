---
name: calibrar
description: Ajusta números de um robô do sumo-sdk depois de testar no dohyo ou na bancada (robô puxando pro lado, curva fraca, não vê a borda, ataca tarde, macro curta ou longa). Use quando pedirem para calibrar, ajustar, retunar, ou quando descreverem um comportamento errado do robô que é questão de número e não de lógica.
---

# Calibrar

Calibrar é mudar **número**, não lógica. Se o robô faz a coisa errada (gira pro lado errado sempre, nunca ataca), é bug na lógica: investigue o código da busca ou da macro, não mexa em número. Se faz a coisa certa na medida errada, é calibração.

## Onde mora cada número

| Sintoma | Arquivo | O que mexer |
|---|---|---|
| RC: anda torto com o gatilho reto | `rc.hpp` | `RC_TRIM_{LEFT,RIGHT}_{FORWARD,REVERSE}_PCT`: baixe a roda mais forte naquele sentido (100 = sem ajuste, 90 = 90%). |
| RC: gira parado rápido/devagar demais | `rc.hpp` | `RC_PIVOT_LIMIT_PCT` |
| RC: curva andando fraca/forte demais | `rc.hpp` | `RC_TURN_ATTENUATION_PCT` (quanto a roda de dentro perde com o stick no fim) |
| RC: velocidade máxima | `rc.hpp` | `MAX_THROTTLE` (o X é sempre 100%) |
| Abertura curta/longa, ângulo errado | `macros.hpp` | os ms (e velocidades) dos passos da macro |
| Abertura não chega/passa do adversário conforme a distância | `macros.hpp` | `DISTANCIA_PERTO_PCT`/`DISTANCIA_LONGE_PCT` (só afetam passos com `true`) |
| Não vê a linha branca / vê linha onde não tem | `robot.hpp` | `LINHA_THRESHOLD_*` |
| Fuga de borda curta/longa | `macros.hpp` | `MACRO_FUGA_LINHA_*` |
| Busca/ataque lento ou rápido | `auto.hpp` | `VEL_*` |
| Ataca de longe/perto demais (sensor de distância) | `auto.hpp` | `LIMIAR_*_MM`, `LIMIAR_LDR` |
| Anda pra trás quando devia ir pra frente, lados trocados | nada no código | polaridade: no RC segure Start por 0,7 s (LED roxo) até acertar, ou use o botão do painel no AUTO. Fica salva no robô. |

Não mexa em pinos (`*_PIN` no `robot.hpp`) para "corrigir" lado ou sentido: todas as macros foram calibradas em cima deles. Use a polaridade.

## Método

1. **Leia o valor real antes de chutar o limiar.** Compile e grave o env de sensores do robô (`<robo>_sensores`), abra o serial (115200) ou o painel de sensores do site, e anote a leitura no preto, no branco e com o adversário na frente/longe. O limiar fica entre as duas leituras, com folga pro lado mais seguro.
2. **Um número por vez.** Mudou dois, não sabe qual resolveu.
3. **Mudanças em passos grandes, depois finos:** dobre/corte pela metade até passar do ponto, depois vá voltando.
4. **Teste igual, várias vezes:** mesma posição de largada, mesma bateria (carga muda tudo), pelo menos 3 vezes.
5. **Macro:** teste primeiro pelo painel (botão de testar macro) e só depois na largada.
6. **Anote** o valor antigo, o novo e o porquê no commit (`tweak(<robo>): ...`). Valores descartados também valem: evitam que alguém repita o teste.

## Cuidado

- Número de um robô não vale para outro. Nunca copie calibração entre robôs sem testar.
- Bateria fraca parece calibração errada. Carregue antes de concluir qualquer coisa.
- Leitura de sensor muda com a luz do lugar e com o dohyo. Recalibre na competição.
