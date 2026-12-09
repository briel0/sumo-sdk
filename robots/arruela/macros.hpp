#pragma once
#include "Parametros.hpp"
#include "RobotTypes.hpp"

// Arruela — as macros e as aberturas que aparecem no site
// (ABERTURAS, no fim do arquivo).
namespace Config {

    // Distância até o adversário na largada, escolhida no site. Nenhuma macro
    // deste robô marca passos com `true` (scalesWithDistance), então 100% =
    // sem efeito. Ver o Marola para o uso de verdade.
    inline Parametro DISTANCIA_PERTO_PCT{"Abertura", "Distancia perto (% do tempo)", "ab_perto", 100, 10, 300};
    inline Parametro DISTANCIA_LONGE_PCT{"Abertura", "Distancia longe (% do tempo)", "ab_longe", 100, 10, 300};

    static const MotionSequence MACRO_FRENTAO = MACRO(
        {100, 100, 200},);

    static const MotionSequence MACRO_FRENTINHA = MACRO(
        {100, 100, 60},);

    static const MotionSequence MACRO_RECUO = MACRO(
        {-80, -80, 60},);

    // Fugas de borda: o ArruelaAuto toca uma delas quando um QRE1113 ve a
    // linha branca. O nome e o lado do sensor que viu — a fuga gira pro lado
    // oposto.
    static const MotionSequence MACRO_FUGA_LINHA_ESQUERDA = MACRO(
        {-100, -100, 150}, // Da re com tudo
        {100, -100, 180}   // Gira pra direita pra fugir
    );

    static const MotionSequence MACRO_FUGA_LINHA_DIREITA = MACRO(
        {-100, -100, 150}, // Da re com tudo
        {-100, 100, 180}   // Gira pra esquerda pra fugir
    );

    static const MotionSequence MACRO_CURVINHA_ESQUERDA = MACRO(
        {-100, 100, 70},
        {100, 50, 180}, 
        {100, -100, 180});

    static const MotionSequence MACRO_CURVINHA_DIREITA = MACRO(
        {-100, 100, 70},
        {50, 100, 180}, 
        {-100, 100, 180});

    static const MotionSequence MACRO_CURVAO_ESQUERDA = MACRO(
        {-100, 100, 70},
        {100, 40, 500}
    );

    static const MotionSequence MACRO_CURVAO_DIREITA = MACRO(
        {100, -100, 70},
        {40, 100, 500}
    );

    // Macro vazia: o MotionPlayer pula o saque cego e o robo cai direto no combate.
    static const MotionSequence MACRO_SEM_SAQUE = {nullptr, 0};

    // Placeholder pra calibrar em bancada: dá ré e volta com tudo. Valores
    // (velocidade/duração) ainda não ajustados.
    static const MotionSequence MACRO_REVENGE = MACRO(
        {100, 100, 460},
        {100, -100, 150},
        {100, 100, 250}, 
        {100,-100,150});

    // Aberturas que aparecem no site, na ordem do site. Uma linha por abertura:
    // nome no site, macro do lado esquerdo, macro do lado direito. Abertura sem
    // lado repete a mesma macro nas duas colunas. Para adicionar uma, crie a
    // macro aqui em cima e acrescente uma linha.
    static const Abertura ABERTURAS[] = {
        {"FRENTÃO", MACRO_FRENTAO, MACRO_FRENTAO},
        {"CURVÃO", MACRO_CURVAO_ESQUERDA, MACRO_CURVAO_DIREITA},
        {"SEM SAQUE", MACRO_SEM_SAQUE, MACRO_SEM_SAQUE},
        {"FRENTINHA", MACRO_FRENTINHA, MACRO_FRENTINHA},
        {"RECUO", MACRO_RECUO, MACRO_RECUO},
        {"CURVINHA", MACRO_CURVINHA_ESQUERDA, MACRO_CURVINHA_DIREITA},
        {"REVENGE", MACRO_REVENGE, MACRO_REVENGE},
    };

}
