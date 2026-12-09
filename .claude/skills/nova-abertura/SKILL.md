---
name: nova-abertura
description: Cria ou muda uma macro de movimento (abertura, saque cego, movimentação inicial) de um robô do sumo-sdk, e liga ela ao site ou a um botão do RC. Use quando pedirem uma macro, abertura, saque ou movimentação nova, ou para trocar a macro de um botão do controle.
---

# Abertura (macro) nova

Tudo fica em `robots/<robo>/`. Não mexa em nada de `core/` para isso.

## 1. Criar a macro — `macros.hpp`

Uma macro é uma lista de passos `{velocidade esquerda, velocidade direita, duração em ms}`:

```cpp
static const MotionSequence MACRO_DIAGONAL_ESQUERDA = MACRO(
    {-100, 100, 50},  // gira pra esquerda
    {100, 100, 150}); // avança

static const MotionSequence MACRO_DIAGONAL_DIREITA = MACRO(
    {100, -100, 50},  // gira pra direita
    {100, 100, 150});
```

- Velocidades vão de -100 a 100. Negativo é ré.
- Girar no lugar pra esquerda: `{-v, v, ms}`. Pra direita: `{v, -v, ms}`.
- Quarto campo opcional `true`: a duração daquele passo escala com a distância escolhida no site (perto/médio/longe, `DISTANCIA_*_PCT` no topo do arquivo). Use só em avanços e rés, nunca em giros.
- Nome: `MACRO_<NOME>` em maiúsculas, com `_ESQUERDA`/`_DIREITA` quando tiver lado.

**Confira o espelho:** a versão da direita deve ser a da esquerda com as rodas trocadas, passo a passo. Erro de cópia aqui (a direita começando a girar pro mesmo lado da esquerda) é o erro mais comum, e o compilador não pega. Compare as duas linha por linha antes de terminar.

## 2. Ligar ao site — tabela `ABERTURAS`, no fim do `macros.hpp`

Acrescente **uma linha**: nome que aparece no site, macro da esquerda, macro da direita.

```cpp
{"Diagonal", MACRO_DIAGONAL_ESQUERDA, MACRO_DIAGONAL_DIREITA},
```

- Abertura sem lado: a mesma macro nas duas colunas.
- O site lista as aberturas na ordem da tabela, e o firmware monta a lista sozinho. Não existe JSON para editar.
- Nome com a primeira letra de cada palavra maiúscula, conectivos (de, da, por, ao...) em minúsculo e siglas como IR mantidas: "Frentão Bolado", "Busca por Distância". Sem aspas e sem barra invertida dentro.
- Para desligar uma abertura sem perder ela, comente a linha com `//`.
- O perfil vai pelo BLE: se passar de 512 bytes o serial avisa no boot (`[BLE] Perfil do site`). O site atual lê em pedaços e funciona; só o app antigo corta. Prefira nomes curtos.

## 3. (Opcional) Ligar a um botão do RC — `rc.hpp`

Na tabela `RC_MACROS`, troque o `SEM_MACRO` do botão pelo nome da macro (sem `&`):

```cpp
{Botao::L1, MACRO_DIAGONAL_ESQUERDA}, // L1 (LB no Xbox)
```

Em robô com arma, bola, setas pra cima/baixo e R3 controlam a arma e precisam ficar `SEM_MACRO`. Se não ficarem, o build para com uma mensagem dizendo isso. É de propósito.

## 4. Compilar e testar

- Compile o AUTO do robô (e o RC, se mexeu no `rc.hpp`). Ver a skill `compilar`.
- Teste na bancada pelo painel do site (botão de testar macro) com o robô suspenso, antes do dohyo.
- No dohyo, ajuste só os tempos (ms) primeiro, uma mudança por vez. Ver a skill `calibrar`.
- Tempos de um robô não valem para outro: peso e motores mudam tudo.

## Não faça

- Não crie macro em `core/`, nem macro "genérica" compartilhada entre robôs.
- Não reordene linhas do `ABERTURAS` sem avisar o piloto: a posição muda o que cada botão do site faz.
