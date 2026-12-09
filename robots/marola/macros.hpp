#pragma once
#include "Parametros.hpp"
#include "RobotTypes.hpp"

// Marola — as macros e as aberturas que aparecem no site
// (ABERTURAS, no fim do arquivo).
namespace Config {

    // Distância até o adversário na largada, escolhida no site. O coeficiente
    // (em %) multiplica só o tempo dos passos marcados com `true` no fim —
    // {esq, dir, ms, true} —, que são os avanços e rés; giros e paradas ficam
    // no tempo fixo. MÉDIO é sempre 100%. Aplicado pelo AutoMode na largada.
    inline Parametro DISTANCIA_PERTO_PCT{"Abertura", "Distancia perto (% do tempo)", "ab_perto", 70, 10, 300};
    inline Parametro DISTANCIA_LONGE_PCT{"Abertura", "Distancia longe (% do tempo)", "ab_longe", 160, 10, 300};

    static const MotionSequence MACRO_FRENTAO = MACRO(
        {100, 100, 300, true});

    static const MotionSequence MACRO_CURVAO_ESQUERDA = MACRO(
        {-100, 100, 70},
        {100, 40, 600}
    );

    static const MotionSequence MACRO_CURVAO_DIREITA = MACRO(
        {100, -100, 70},
        {40, 100, 500}
    );

    // Macro vazia: o MotionPlayer pula o saque cego e o robo cai direto no combate.
    static const MotionSequence MACRO_SEM_SAQUE = {nullptr, 0};

    // -----------------------------------------------------------------------
    // Aberturas portadas do firmware antigo (o switch de saques por letra).
    // Velocidade convertida de 0-255 pra 0-100; os tempos são os originais,
    // com o multiplicador de distância (multDist) em 1.0 — ainda não
    // calibrados no Marola. Os passos {0, 0, ms} são as paradas do original,
    // e os marcados com `true` são os que o original multiplicava por multDist.
    // -----------------------------------------------------------------------

    // 'f': rampa de aceleração até o talo, depois segue reto.
    static const MotionSequence MACRO_FRENTAO_PROGRESSIVO = MACRO(
        {19, 19, 4}, {24, 24, 4}, {28, 28, 4}, {33, 33, 4}, {38, 38, 4},
        {50, 50, 8}, {63, 63, 8}, {77, 77, 8}, {89, 89, 12},
        {100, 100, 200, true});

    // 'F': frentão anti pescador, no talo desde o primeiro instante.
    static const MotionSequence MACRO_FRENTAO_BOLADO = MACRO(
        {100, 100, 250, true});

    // 'e': fica parado antes de cair no combate.
    static const MotionSequence MACRO_ESPERA = MACRO(
        {0, 0, 400});

    // 'b' com o lado "frente": só a ré.
    static const MotionSequence MACRO_COSTAS_RETO = MACRO(
        {-100, -100, 150, true},
        {0, 0, 10});

    // 'b': ré, giro curto pro lado escolhido e avanço.
    static const MotionSequence MACRO_COSTAS_ESQUERDA =
        MACRO(
        {-100, -100, 120, true},
        {-100, 100, 30},
        {100, 100, 160, true},
        {0, 0, 10});

    static const MotionSequence MACRO_COSTAS_DIREITA =
        MACRO(
        {-100, -100, 120, true},
        {100, -100, 30},
        {100, 100, 160, true},
        {0, 0, 10});

    // 'c': curva leve.
    static const MotionSequence MACRO_CURVA_LEVE_ESQUERDA =
        MACRO(
        {-100, 100, 20},
        {100, 100, 120, true},
        {0, 0, 10},
        {100, -100, 70},
        {0, 0, 10});

    static const MotionSequence MACRO_CURVA_LEVE_DIREITA =
        MACRO(
        {100, -100, 20},
        {100, 100, 120, true},
        {0, 0, 10},
        {-100, 100, 70},
        {0, 0, 10});

    // 'C': curva pesada, com bote no final.
    static const MotionSequence MACRO_CURVA_PESADA_ESQUERDA =
        MACRO(
        {-100, 100, 40},
        {100, 100, 170, true},
        {0, 0, 10},
        {100, -100, 100},
        {100, 100, 50, true},
        {0, 0, 10});

    static const MotionSequence MACRO_CURVA_PESADA_DIREITA =
        MACRO(
        {100, -100, 40},
        {100, 100, 170, true},
        {0, 0, 10},
        {-100, 100, 100},
        {100, 100, 50, true},
        {0, 0, 10});

    // 'd': diagonal.
    static const MotionSequence MACRO_DIAGONAL_ESQUERDA =
        MACRO(
        {-100, 100, 70},
        {100, 100, 150, true},
        {0, 0, 10},
        {100, -100, 70});

    static const MotionSequence MACRO_DIAGONAL_DIREITA = MACRO(
        {100, -100, 70},
        {100, 100, 150, true},
        {0, 0, 10},
        {-100, 100, 70});

    // 'v': movimento em V.
    static const MotionSequence MACRO_V_ESQUERDA =
        MACRO(
        {-100, 100, 40},
        {100, 100, 140, true},
        {0, 0, 10},
        {100, -100, 190},
        {0, 0, 10},
        {100, 100, 180, true});

    static const MotionSequence MACRO_V_DIREITA =
        MACRO(
        {100, -100, 40},
        {100, 100, 140, true},
        {0, 0, 10},
        {-100, 100, 190},
        {0, 0, 10},
        {100, 100, 180, true});

    // 'a': aquele lá.
    static const MotionSequence MACRO_AQUELE_LA_ESQUERDA =
        MACRO(
        {-100, 100, 60},
        {100, 100, 110, true},
        {0, 0, 20},
        {100, -100, 130},
        {0, 0, 10});

    static const MotionSequence MACRO_AQUELE_LA_DIREITA =
        MACRO(
        {100, -100, 60},
        {100, 100, 110, true},
        {0, 0, 20},
        {-100, 100, 130},
        {0, 0, 10});

    // 'g': giro de 45° e espera parado.
    static const MotionSequence MACRO_GIRO_45_ESQUERDA = MACRO(
        {-100, 100, 50},
        {0, 0, 500});

    static const MotionSequence MACRO_GIRO_45_DIREITA = MACRO(
        {100, -100, 50},
        {0, 0, 500});

    // 'j': desempate.
    static const MotionSequence MACRO_DESEMPATE_ESQUERDA = MACRO(
        {-100, 100, 150},
        {0, 0, 20});

    static const MotionSequence MACRO_DESEMPATE_DIREITA = MACRO(
        {100, -100, 150},
        {0, 0, 20});

    // Fugas de borda: o MarolaAuto toca uma delas quando um QRE1113 ve a
    // linha branca. O nome e o lado do sensor que viu — a fuga gira pro lado
    // oposto.
    static const MotionSequence MACRO_FUGA_LINHA_ESQUERDA = MACRO(
        {-100, -100, 125}, // Da re com tudo
        {100, -100, 120}   // Gira pra direita pra fugir
    );

    static const MotionSequence MACRO_FUGA_LINHA_DIREITA = MACRO(
        {-100, -100, 125}, // Da re com tudo
        {-100, 100, 120}   // Gira pra esquerda pra fugir
    );

    // Giro inicial da ASA 100MS + GIRO (MarolaAuto::ASA_DELAY_100_GIRO): toca uma
    // vez ao entrar em combate, antes do avanço reto — o lado vem da direção
    // escolhida no site (cfg.lado), igual ao saque cego. Ajuste
    // velocidade/duração aqui pra calibrar o ângulo — nenhum outro arquivo
    // precisa mudar.
    static const MotionSequence MACRO_GIRO_INICIAL_ESQUERDA = MACRO(
        {-100, 100, 35});

    static const MotionSequence MACRO_GIRO_INICIAL_DIREITA = MACRO(
        {100, -100, 35});

    // Aberturas que aparecem no site, na ordem do site. Uma linha por abertura:
    // nome no site, macro do lado esquerdo, macro do lado direito. Abertura sem
    // lado repete a mesma macro nas duas colunas. Para adicionar uma, crie a
    // macro aqui em cima e acrescente uma linha.
    static const Abertura ABERTURAS[] = {
        {"FRENTAO", MACRO_FRENTAO, MACRO_FRENTAO},
        {"SEM SAQUE", MACRO_SEM_SAQUE, MACRO_SEM_SAQUE},
        {"CURVAO", MACRO_CURVAO_ESQUERDA, MACRO_CURVAO_DIREITA},
        {"FRENTAO PROGRESSIVO", MACRO_FRENTAO_PROGRESSIVO, MACRO_FRENTAO_PROGRESSIVO},
        {"FRENTAO BOLADO", MACRO_FRENTAO_BOLADO, MACRO_FRENTAO_BOLADO},
        {"ESPERA", MACRO_ESPERA, MACRO_ESPERA},
        {"COSTAS RETO", MACRO_COSTAS_RETO, MACRO_COSTAS_RETO},
        {"COSTAS", MACRO_COSTAS_ESQUERDA, MACRO_COSTAS_DIREITA},
        {"CURVA LEVE", MACRO_CURVA_LEVE_ESQUERDA, MACRO_CURVA_LEVE_DIREITA},
        {"CURVA PESADA", MACRO_CURVA_PESADA_ESQUERDA, MACRO_CURVA_PESADA_DIREITA},
        {"DIAGONAL", MACRO_DIAGONAL_ESQUERDA, MACRO_DIAGONAL_DIREITA},
        {"V", MACRO_V_ESQUERDA, MACRO_V_DIREITA},
        {"AQUELE LA", MACRO_AQUELE_LA_ESQUERDA, MACRO_AQUELE_LA_DIREITA},
        {"GIRO 45", MACRO_GIRO_45_ESQUERDA, MACRO_GIRO_45_DIREITA},
        {"DESEMPATE", MACRO_DESEMPATE_ESQUERDA, MACRO_DESEMPATE_DIREITA},
    };

}
