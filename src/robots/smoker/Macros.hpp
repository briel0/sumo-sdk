#pragma once
#include "RobotTypes.hpp"

// Smoker — a tática: aberturas, tabelas indexadas pelo id do site e o
// perfil que o painel lê.
namespace Config {

    // Distância até o adversário na largada, escolhida no site. Nenhuma macro
    // deste robô marca passos com `true` (scalesWithDistance), então 100% =
    // sem efeito. Ver o Marola para o uso de verdade.
    static constexpr int DISTANCIA_PERTO_PCT = 100;
    static constexpr int DISTANCIA_LONGE_PCT = 100;

    // -----------------------------------------------------------------------
    // ABERTURAS (saque cego). Cada uma tem um par ESQ/DIR indexado pelo mesmo id
    // nas TABELA_MACROS_* la embaixo: o AutoMode toca a DIR quando o piloto marca
    // "DIREITA" na HUD, e a ESQ em qualquer outro caso.
    // Formato do passo: {velocidade esquerda, velocidade direita, duracao em ms}.
    // -----------------------------------------------------------------------

    // Desativadas temporariamente: só FRENTÃO, FRENTINHO e SEM SAQUE ficam
    // disponíveis no Smoker por enquanto. Definições e tabelas mantidas comentadas pra
    // religar rápido depois, sem precisar reescrever nada.
    /*
    static const MotionSequence CURVA_ESQ = MACRO(
        {-100,  100, 100}, // giro no eixo pra esquerda
        { 100,   40, 144}, // arco aberto, roda de dentro segurando
        { 100, -100, 120}, // giro no eixo de volta pra direita
        {  50,   50,  75}  // avanço curto pra assentar
    );

    static const MotionSequence CURVA_DIR = MACRO(
        { 100, -100, 100}, // giro no eixo pra direita
        {  50,  100, 144}, // arco aberto, roda de dentro segurando
        {-100,  100, 130}, // giro no eixo de volta pra esquerda
        {  50,   50,  75}  // avanço curto pra assentar
    );

    // CURVÃO, portado do curvao (3/4 do dohyo): mesma ideia da CURVA com o arco
    // muito mais aberto — a roda de dentro cai a 20 e depois a 8 (50 e 20 na matriz
    // original), fechando um raio bem maior ao longo de ~470 ms de arco.
    static const MotionSequence CURVAO_ESQ = MACRO(
        {-100,  100,  70}, // giro no eixo pra esquerda
        { 100,   20, 170}, // arco abrindo
        { 100,    8, 300}, // arco no raio máximo
        { 100, -100, 120}, // giro no eixo de volta pra direita
        { 100,  100,  30}  // avanço curto pra assentar
    );

    static const MotionSequence CURVAO_DIR = MACRO(
        { 100, -100,  70}, // giro no eixo pra direita
        {  27,  100, 150}, // arco abrindo
        {  16,  100, 220}, // arco no raio máximo
        {-100,  100, 150}, // giro no eixo de volta pra esquerda
        { 100,  100,  60}  // avanço curto pra assentar
    );

    // EM V, portado do emV (3/4 do dohyo): avança reto, gira no eixo e avança reto
    // de novo — o vértice do V é o giro do meio. Abre com um giro curto que aponta
    // a primeira perna pro lado escolhido.
    static const MotionSequence EM_V_ESQ = MACRO(
        {-100,  100,  40}, // aponta pra esquerda
        { 100,  100, 155}, // primeira perna do V
        { 100, -100, 190}, // vértice: giro no eixo
        { 100,  100, 170}  // segunda perna do V
    );

    static const MotionSequence EM_V_DIR = MACRO(
        { 100, -100,  45}, // aponta pra direita
        { 100,  100, 190}, // primeira perna do V
        {-100,  100, 155}, // vértice: giro no eixo
        { 100,  100, 200}  // segunda perna do V
    );

    // VZINHO, portado do vzinho: o mesmo V SEM o giro de entrada — larga reto e o
    // primeiro desvio já é o vértice. O lado escolhido só muda pra onde ele vira.
    static const MotionSequence VZINHO_ESQ = MACRO(
        { 100,  100, 190}, // primeira perna, reto da largada
        { 100, -100, 180}, // vértice: giro no eixo
        { 100,  100, 180}  // segunda perna do V
    );

    static const MotionSequence VZINHO_DIR = MACRO(
        { 100,  100, 190}, // primeira perna, reto da largada
        {-100,  100, 155}, // vértice: giro no eixo
        { 100,  100, 190}  // segunda perna do V
    );

    // VZÃO, portado do vzao: V com giro de entrada mais longo que o do EM V e
    // vértice mais fechado.
    static const MotionSequence VZAO_ESQ = MACRO(
        {-100,  100,  90}, // aponta pra esquerda
        { 100,  100, 145}, // primeira perna do V
        { 100, -100, 200}, // vértice: giro no eixo
        { 100,  100, 170}  // segunda perna do V
    );

    static const MotionSequence VZAO_DIR = MACRO(
        { 100, -100,  90}, // aponta pra direita
        { 100,  100, 170}, // primeira perna do V
        {-100,  100, 145}, // vértice: giro no eixo
        { 100,  100, 170}  // segunda perna do V
    );

    // RECUO: ré curta em arco, uma roda segurando a outra. É a única abertura que
    // larga andando pra trás — o robô cede terreno em vez de disputá-lo, e apresenta
    // ao adversário a asa, que abre pro lado oposto ao escolhido (ver a regra da asa
    // no _largada).
    //
    // Os nomes são pelo LADO SELECIONADO, não pelo sentido do arco: RECUO_LADO_DIR é
    // o que roda com "DIREITA" escolhida na HUD.
    static const MotionSequence RECUO_LADO_DIR = MACRO({-60, -100, 180});
    static const MotionSequence RECUO_LADO_ESQ = MACRO({-100, -60, 180});

    // DESEMPATE: deriva curta pra um lado e giro no próprio eixo, terminando de lado
    // em relação a quem larga de frente. Mesma regra de asa do RECUO — ela abre pro
    // lado oposto ao escolhido, ou seja, pro lado de onde o robô está saindo.
    static const MotionSequence DESEMPATE_LADO_DIR =
        MACRO(
        {  85,  100, 120}, // deriva: a roda de dentro segura, o robô sai de lado
        {-100,  100, 180}  // giro no próprio eixo, fechando a posição
    );

    static const MotionSequence DESEMPATE_LADO_ESQ = MACRO(
        { 100,   85, 120}, // espelhado
        { 100, -100, 180}
    );
    */

    // FRENTÃO, portado do frenteSemDelay: {255, 255, 200} -> {100, 100, 200}.
    // Avanço reto de ~3/4 do dohyo em força máxima, sem curva de aceleração.
    static const MotionSequence ABERTURA_FRENTAO = MACRO({100, 100, 200});

    // FRENTINHO, portado do frentinho: {127, 127, 200} -> {50, 50, 200}.
    // Mesmo avanço reto, meia força: ~1/4 do dohyo.
    static const MotionSequence ABERTURA_FRENTINHO = MACRO({50, 50, 200});

    // Macro vazia: o MotionPlayer pula o saque cego e o robo cai direto no combate.
    static const MotionSequence MACRO_SEM_SAQUE = {nullptr, 0};

    // Fugas de borda: o SmokerAuto toca uma delas quando um QRE1113 ve a
    // linha branca. O nome e o lado do sensor que viu — a fuga gira pro lado
    // oposto. Tempos copiados do Arruela, ainda nao calibrados no Smoker.
    static const MotionSequence MACRO_FUGA_LINHA_ESQUERDA = MACRO(
        {-100, -100, 280}, // Da re com tudo
        {100, -100, 180}   // Gira pra direita pra fugir
    );

    static const MotionSequence MACRO_FUGA_LINHA_DIREITA = MACRO(
        {-100, -100, 280}, // Da re com tudo
        {-100, 100, 180}   // Gira pra esquerda pra fugir
    );

    static constexpr const char *UI_PROFILE_JSON = R"({
        "robot_name": "Smoker",
        "macros": [
            {"id": 0, "name": "FRENTÃO"},
            {"id": 1, "name": "FRENTINHO"},
            {"id": 2, "name": "SEM SAQUE"}
        ],
        "searches": [
            {"id": 1, "name": "BUSCA PADRAO"},
            {"id": 2, "name": "BUSCA IR"},
            {"id": 3, "name": "BUSCA PINBALL"}
        ],
        "has_weapons": true
    })";

    // As duas tabelas andam juntas pelo mesmo id da UI e precisam ter o mesmo
    // tamanho (tem um static_assert no AutoMode.cpp cobrando isso). As aberturas
    // sem lado — FRENTÃO, FRENTINHO e SEM SAQUE — repetem nas duas.
    //
    // Só FRENTÃO, FRENTINHO e SEM SAQUE estão ligadas — as demais entradas (e
    // suas MotionSequence lá em cima) ficam comentadas pra religar rápido
    // depois. Ao religar, o id na tabela tem que bater com o do UI_PROFILE_JSON.
    static const MotionSequence *const TABELA_MACROS_ESQ[] = {
        &ABERTURA_FRENTAO,   // 0 - FRENTÃO
        &ABERTURA_FRENTINHO, // 1 - FRENTINHO
        &MACRO_SEM_SAQUE,    // 2 - SEM SAQUE
        // &CURVA_ESQ,          // 3 - CURVA
        // &CURVAO_ESQ,         // 4 - CURVÃO
        // &EM_V_ESQ,           // 5 - EM V
        // &VZINHO_ESQ,         // 6 - VZINHO
        // &VZAO_ESQ,           // 7 - VZÃO
        // &RECUO_LADO_ESQ,     // 8 - RECUO
        // &DESEMPATE_LADO_ESQ, // 9 - DESEMPATE
    };

    static const MotionSequence *const TABELA_MACROS_DIR[] = {
        &ABERTURA_FRENTAO,   // 0 - FRENTÃO
        &ABERTURA_FRENTINHO, // 1 - FRENTINHO
        &MACRO_SEM_SAQUE,    // 2 - SEM SAQUE
        // &CURVA_DIR,          // 3 - CURVA
        // &CURVAO_DIR,         // 4 - CURVÃO
        // &EM_V_DIR,           // 5 - EM V
        // &VZINHO_DIR,         // 6 - VZINHO
        // &VZAO_DIR,           // 7 - VZÃO
        // &RECUO_LADO_DIR,     // 8 - RECUO
        // &DESEMPATE_LADO_DIR, // 9 - DESEMPATE
    };

}
