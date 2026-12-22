#pragma once
#include "Parametros.hpp"
#include "RobotTypes.hpp"

// Fuego — as aberturas que aparecem no site (ABERTURAS, no fim do arquivo).
namespace Config {

    // Exigidos pelo AutoMode. Sem macro com passos `true` (scalesWithDistance),
    // então 100% = sem efeito.
    inline Parametro DISTANCIA_PERTO_PCT{"Abertura", "Distancia perto (% do tempo)", "ab_perto", 100, 10, 300};
    inline Parametro DISTANCIA_LONGE_PCT{"Abertura", "Distancia longe (% do tempo)", "ab_longe", 100, 10, 300};

    // Macro vazia: o robô cai direto na busca, que é o giro por ângulo. Nada
    // por tempo se mistura ao giro que está sendo medido.
    static const MotionSequence MACRO_SEM_SAQUE = {nullptr, 0};

    static const Abertura ABERTURAS[] = {
        {"Sem Saque", MACRO_SEM_SAQUE, MACRO_SEM_SAQUE},
    };

}
