---
name: nova-busca
description: Cria uma busca (estratégia de procurar e atacar o adversário) nova no modo AUTO de um robô do sumo-sdk, que aparece como opção no site. Use quando pedirem busca, estratégia ou comportamento novo de combate no AUTO.
---

# Busca nova

Uma busca é código de verdade (lê sensores, decide motores a cada volta do loop). Ela fica em dois arquivos do robô: `robots/<robo>/auto.hpp` e `auto.cpp`. São 3 passos, e o `configure()` não muda: ele acha a busca pela tabela.

Antes de escrever, leia as buscas que o robô já tem no `auto.cpp`. Quase sempre a nova é uma variação de uma existente: copie a mais parecida e mude o necessário.

O Marola é exceção: as "buscas" dele são só configuração (atraso da asa, giro inicial), a tabela dele não aponta para função e cada id é tratado num `case` do `configure()`.

## 1. Id — `enum Busca`, no topo do `auto.hpp`

```cpp
enum Busca : int {
    BUSCA_PADRAO = 1,
    ...
    BUSCA_ZIGUEZAGUE = 8, // próximo número livre
};
```

Nunca reaproveite nem renumere um id existente: o site guarda o número.

## 2. A função — declarar no `auto.hpp`, escrever no `auto.cpp`

Mesma assinatura das outras buscas do robô: ela recebe o retrato dos sensores daquele ciclo (`Leitura` no Arruela, `LeituraCaipora`, `LeituraSmoker`), montado pelo `engage()`. A busca não lê sensor por conta própria.

```cpp
void buscaZiguezague(const Leitura &l);
```

Padrões do código:
- Girar procurando: `_drive.spin(Direction::Left, VEL)`. Andar: `_drive.setSpeed(esq, dir)`. No Arruela, `girarProcurando(l, VEL)` já faz "lateral orienta, senão gira pro último lado".
- Lembre o último lado onde viu o adversário em `_ultimoLado` e gire pra ele quando perder.
- Números (velocidades, limiares, tempos) viram `static constexpr` ou `Parametro` com nome em maiúsculas no `auto.hpp`, com um comentário do que fazem. Nada de número solto no meio da lógica.
- Nunca use `delay()`: trava o loop, e o robô para de ver a borda. Para tempo, guarde `millis()` e compare.
- A fuga de borda (linha branca) já fica por cima de qualquer busca. Não reimplemente.
- Se a busca depende de um sensor que pode falhar no boot, ela mesma cai na padrão no começo, como a `buscaToF` do Arruela: `if(!_toFOk) { buscaPadrao(l); return; }`.
- Se ela usa o ToF do Arruela, inclua no `buscaUsaToF()`: o `engage()` só lê o sensor para as buscas listadas ali.
- Nomes da tática em português (`buscaZiguezague`, `_ultimoLado`).

## 3. Nome no site e ligação — tabela `BUSCAS`, no fim da classe no `auto.hpp`

```cpp
{BUSCA_ZIGUEZAGUE, "Ziguezague", &ArruelaAuto::buscaZiguezague},
```

O site mostra na ordem da tabela. O firmware monta a lista sozinho; não há JSON para editar. A primeira linha é a busca padrão: id desconhecido cai nela, então não ponha a nova no topo.

## 4. Compilar e testar

- Compile o AUTO do robô (skill `compilar`).
- Primeiro na bancada com o robô suspenso, olhando o serial (`pio device monitor -b 115200`); depois no dohyo.
- Ajuste os números um por vez (skill `calibrar`).
