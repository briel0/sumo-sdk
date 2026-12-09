---
name: nova-busca
description: Cria uma busca (estratégia de procurar e atacar o adversário) nova no modo AUTO de um robô do sumo-sdk, que aparece como opção no site. Use quando pedirem busca, estratégia ou comportamento novo de combate no AUTO.
---

# Busca nova

Uma busca é código de verdade (lê sensores, decide motores a cada volta do loop). Ela fica em dois arquivos do robô: `robots/<robo>/auto.hpp` e `auto.cpp`. São 4 passos.

Antes de escrever, leia as buscas que o robô já tem no `auto.cpp`. Quase sempre a nova é uma variação de uma existente: copie a mais parecida e mude o necessário.

## 1. Id — `enum Busca`, no topo do `auto.hpp`

```cpp
enum Busca : int {
    BUSCA_PADRAO = 1,
    ...
    BUSCA_ZIGUEZAGUE = 8, // próximo número livre
};
```

Nunca reaproveite nem renumere um id existente: o site guarda o número.

## 2. Nome no site — tabela `BUSCAS`, logo abaixo do enum

```cpp
{BUSCA_ZIGUEZAGUE, "ZIGUEZAGUE"},
```

O site mostra na ordem da tabela. O firmware monta a lista sozinho; não há JSON para editar.

## 3. A função — declarar no `auto.hpp`, escrever no `auto.cpp`

Mesma assinatura das outras buscas do robô (ela recebe o que os sensores viram):

```cpp
void buscaZiguezague(bool viuEsq, bool viuDir, bool viuFrente);
```

Padrões do código:
- Girar procurando: `_drive.spin(Direction::Left, VEL)`. Andar: `_drive.setSpeed(esq, dir)`.
- Lembre o último lado onde viu o adversário em `_ultimoLado` e gire pra ele quando perder.
- Números (velocidades, limiares, tempos) viram `static constexpr` com nome em maiúsculas no `auto.hpp`, com um comentário do que fazem. Nada de número solto no meio da lógica.
- Nunca use `delay()`: trava o loop, e o robô para de ver a borda. Para tempo, guarde `millis()` e compare.
- A fuga de borda (linha branca) já fica por cima de qualquer busca. Não reimplemente.
- Nomes da tática em português (`buscaZiguezague`, `_ultimoLado`).

## 4. Ligar o id à função — `configure()` no `auto.cpp`

```cpp
case BUSCA_ZIGUEZAGUE:
    _buscaAtual = &ArruelaAuto::buscaZiguezague;
    Serial.println("[ARRUELA] Busca ZIGUEZAGUE.");
    break;
```

Se a busca depende de um sensor que pode falhar no boot, faça como a `BUSCA_TOF` do Arruela: caia na busca padrão e avise no serial.

## 5. Compilar e testar

- Compile o AUTO do robô (skill `compilar`).
- Primeiro na bancada com o robô suspenso, olhando o serial (`pio device monitor -b 115200`); depois no dohyo.
- Ajuste os números um por vez (skill `calibrar`).
