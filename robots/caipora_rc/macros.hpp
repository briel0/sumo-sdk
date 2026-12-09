#pragma once
#include "RobotTypes.hpp"

// Caipora (RC) — a tática: aberturas, tabelas indexadas pelo id do site e o
// perfil que o painel lê.
namespace Config {

    static const MotionSequence MACRO_FRENTAO = MACRO({100, 100, 170});

    static const MotionSequence MACRO_DIAGONAL = MACRO({-100, 100, 50}, {100, 100, 100});

    // Macro vazia: mantém o mesmo índice 2 da tabela do AUTO (não usada pelo
    // RCMode hoje, mas TABELA_MACROS_ESQ/DIR precisam bater com o formato
    // que o resto do código espera).
    static const MotionSequence MACRO_SEM_SAQUE = {nullptr, 0};

    static const MotionSequence *const TABELA_MACROS_ESQ[] = {&MACRO_FRENTAO, &MACRO_DIAGONAL, &MACRO_SEM_SAQUE};

    static const MotionSequence *const TABELA_MACROS_DIR[] = {&MACRO_FRENTAO, &MACRO_DIAGONAL, &MACRO_SEM_SAQUE};

}
