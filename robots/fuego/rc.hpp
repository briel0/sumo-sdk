#pragma once
#include "Parametros.hpp"
#include "RobotTypes.hpp"

// Fuego — pilotagem no modo RC. Com o giroscópio, quem dirige é o rc_piloto.hpp.
// Os grupos "Giro" e "Andar" (robot.hpp) também valem no RC.
namespace Config {

    // Velocidade Máxima (Pra Frente, Pra Trás). O X (frentão) ignora.
    inline Parametro MAX_THROTTLE{"RC", "Velocidade maxima (%)", "rc_max", 100, 0, 100};
    // Velocidade de giro com o stick no fim, parado e andando.
    inline Parametro RC_GIRO_MAX_DPS{"RC", "Giro parado (graus/s)", "rc_giro_dps", 360, 60, 1500};
    // Com o stick no começo, parado.
    inline Parametro RC_GIRO_MIN_DPS{"RC", "Giro parado minimo (graus/s)", "rc_giro_min", 90, 0, 600};
    inline Parametro RC_CURVA_MAX_DPS{"RC", "Curva andando (graus/s)", "rc_curva_dps", 250, 60, 1500};

    // Daqui até os macros: só vale se o giroscópio não subir (pilotagem padrão
    // do RCMode).
    inline Parametro RC_PIVOT_LIMIT_PCT{"RC sem giro", "Giro parado (%)", "rc_giro", 43, 0, 100};
    inline Parametro RC_TURN_ATTENUATION_PCT{"RC sem giro", "Curva: freio da roda de dentro (%)", "rc_curva", 90, 0,
                                             100};
    inline Parametro RC_TRIM_LEFT_FORWARD_PCT{"RC sem giro", "Roda esquerda na frente (%)", "rc_esq_fr", 100, 0, 100};
    inline Parametro RC_TRIM_RIGHT_FORWARD_PCT{"RC sem giro", "Roda direita na frente (%)", "rc_dir_fr", 100, 0, 100};
    inline Parametro RC_TRIM_LEFT_REVERSE_PCT{"RC sem giro", "Roda esquerda na re (%)", "rc_esq_re", 100, 0, 100};
    inline Parametro RC_TRIM_RIGHT_REVERSE_PCT{"RC sem giro", "Roda direita na re (%)", "rc_dir_re", 100, 0, 100};

    // Nenhum botão tem macro ainda.
    static constexpr BotaoMacro RC_MACROS[] = {
        {Botao::Quadrado, SEM_MACRO},     // quadrado (X no Xbox)
        {Botao::Triangulo, SEM_MACRO},    // triângulo (Y no Xbox)
        {Botao::Bola, SEM_MACRO},         // bola (B no Xbox)
        {Botao::L1, SEM_MACRO},           // L1 (LB no Xbox)
        {Botao::R1, SEM_MACRO},           // R1 (RB no Xbox)
        {Botao::SetaEsquerda, SEM_MACRO}, // seta esquerda
        {Botao::SetaDireita, SEM_MACRO},  // seta direita
        {Botao::SetaCima, SEM_MACRO},     // seta pra cima
        {Botao::SetaBaixo, SEM_MACRO},    // seta pra baixo
        {Botao::R3, SEM_MACRO},           // R3 (apertar o analógico direito)
    };

}
