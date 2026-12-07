#pragma once
#include "RobotTypes.hpp"

// Caipora — a tática: aberturas, tabelas indexadas pelo id do site e o
// perfil que o painel lê.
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

    // Formato compacto, sem espaço nenhum: em "macros" o id é a posição na lista
    // (a mesma das TABELA_MACROS_*), e em "searches" cada item é [id, nome].
    static constexpr const char *UI_PROFILE_JSON =
        R"({"robot_name":"Caipora",)"
        R"("macros":["FRENTÃO","DIAGONAL","SEM SAQUE"],)"
        R"("searches":[[2,"RÁPIDA DEFENSIVA"],[3,"LENTA DEFENSIVA"],[4,"RÁPIDA OFENSIVA"],[5,"LENTA OFENSIVA"]],)"
        R"("has_weapons":true})";

    static const MotionSequence *const TABELA_MACROS_ESQ[] = {&MACRO_FRENTAO, &MACRO_DIAGONAL, &MACRO_SEM_SAQUE};

    static const MotionSequence *const TABELA_MACROS_DIR[] = {&MACRO_FRENTAO, &MACRO_DIAGONAL, &MACRO_SEM_SAQUE};

}
