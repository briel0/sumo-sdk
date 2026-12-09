#pragma once
#include "RobotTypes.hpp"

// Caipora — as macros e as aberturas que aparecem no site
// (ABERTURAS, no fim do arquivo).
namespace Config {

    // Distância até o adversário na largada, escolhida no site. Nenhuma macro
    // deste robô marca passos com `true` (scalesWithDistance), então 100% =
    // sem efeito. Ver o Marola para o uso de verdade.
    static constexpr int DISTANCIA_PERTO_PCT = 100;
    static constexpr int DISTANCIA_LONGE_PCT = 100;

    static const MotionSequence MACRO_FRENTAO = MACRO({100, 100, 250});

    static const MotionSequence MACRO_DIAGONAL = MACRO({-100, 100, 50}, {100, 100, 100});

    // Macro vazia: o MotionPlayer pula o saque cego e o robo cai direto no combate.
    static const MotionSequence MACRO_SEM_SAQUE = {nullptr, 0};

    // Aberturas que aparecem no site, na ordem do site. Uma linha por abertura:
    // nome no site, macro do lado esquerdo, macro do lado direito. Abertura sem
    // lado repete a mesma macro nas duas colunas. Para adicionar uma, crie a
    // macro aqui em cima e acrescente uma linha.
    static const Abertura ABERTURAS[] = {
        {"FRENTÃO", MACRO_FRENTAO, MACRO_FRENTAO},
        {"DIAGONAL", MACRO_DIAGONAL, MACRO_DIAGONAL},
        {"SEM SAQUE", MACRO_SEM_SAQUE, MACRO_SEM_SAQUE},
    };

}
