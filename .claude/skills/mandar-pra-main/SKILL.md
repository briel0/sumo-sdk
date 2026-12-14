---
name: mandar-pra-main
description: Leva uma mudança do sumo-sdk até a main pelo fluxo da equipe (branch, commits, push, pull request, CI e aprovação). Use quando pedirem para subir, commitar, pushar, abrir PR ou mandar algo para a main.
---

# Mandar para a main

A `main` é protegida: ninguém dá push direto nela. Toda mudança entra por pull request (PR), com o build do CI e a aprovação de um dono do código (`.github/CODEOWNERS`). Não precisa de fork: uma branch no próprio repo basta.

## 1. Branch

Nunca trabalhe na `main`. Antes de mexer:

```
git switch main
git pull
git switch -c tipo/descricao-curta     # ex.: feat/abertura-diagonal-marola, tweak/limiar-linha-smoker
```

## 2. Commits

Um assunto por commit. Mudança de comportamento do robô nunca vai junto com reorganização de código.

Mensagem em **inglês** (assunto e corpo), no formato `tipo(escopo): o que mudou`, no imperativo e sem ponto final:

| Tipo | Quando |
|---|---|
| `feat` | coisa nova (abertura, busca, botão) |
| `tweak` | só calibração (números) |
| `fix` | conserto de bug |
| `refactor` | reorganização sem mudar o comportamento |
| `docs`, `chore`, `ci`, `build` | documentação, limpeza, CI, platformio.ini |

O escopo é o robô ou a parte: `tweak(smoker): lower line threshold`, `feat(rc): add L1 macro binding`. No corpo, explique **o porquê** e, em calibração, o valor antigo, o novo e o que foi testado.

Antes de commitar, olhe o que vai entrar (`git status`, `git diff`). **Nunca** commite:
- `platformio.local.ini` (configuração da sua máquina);
- `.pio/` (build);
- senhas, tokens, arquivos pessoais.

## 3. Push e PR

```
git push -u origin tipo/descricao-curta
gh pr create --base main
```

Na descrição do PR: o que mudou, por quê, em qual robô, e **como foi testado** (compilou? bancada? dohyo?). Se ainda não testou no robô, escreva isso.

## 4. CI e aprovação

- O GitHub Actions compila os 12 envs no PR. Todos precisam ficar verdes. Se um falhar, abra o log do job, corrija na mesma branch e dê push de novo: o PR atualiza sozinho.
- Um dono do código precisa aprovar. Push novo depois da aprovação derruba a aprovação: peça de novo.
- Quem dá o merge é quem aprovou, ou você depois da aprovação. Nunca use `--admin` para pular a aprovação.
- **Exceção: PR do dono do repo** (o único em `.github/CODEOWNERS`). O GitHub não deixa ninguém aprovar o próprio PR, então o dono passa por cima da aprovação, nunca do CI. O ruleset exige o check `ci-ok` (que resume os 12 builds). Ele permite bypass só pelo PR, nunca com push direto na main. O merge espera o CI e entra:

  ```
  gh pr checks --watch && gh pr merge --admin --merge --delete-branch
  ```

  Um agente de IA só roda isso quando o dono pedir o merge daquele PR.

## 5. Depois do merge

```
git switch main
git pull
git branch -d tipo/descricao-curta
```

## Agente de IA

Commit, push e PR são ações visíveis para a equipe. Faça só quando a pessoa pedir, mostre o que vai entrar antes, e nunca faça merge sozinho.
