#pragma once
#include "Parametros.hpp"

// Smoker — pilotagem no modo RC.
namespace Config {

    inline Parametro MAX_THROTTLE{"RC", "Velocidade maxima (%)", "rc_max", 90, 0, 100};
    // Mistura do RC, a mesma do Briga (ver o fim do RCMode::run()).
    // giro parado com o stick no fim (Briga: 110/255)
    inline Parametro RC_PIVOT_LIMIT_PCT{"RC", "Giro parado (%)", "rc_giro", 43, 0, 100};
    // quanto a roda de dentro perde com o stick no fim
    inline Parametro RC_TURN_ATTENUATION_PCT{"RC", "Curva: freio da roda de dentro (%)", "rc_curva", 90, 0, 100};

    // Ajuste de cada roda, para o robô andar reto com motores desiguais: quanto
    // (em %) aquela roda recebe naquele sentido. 100 = sem ajuste; 90 = a roda
    // gira a 90% do que giraria. Vale antes da curva. (Briga: direita na ré 90.)
    inline Parametro RC_TRIM_LEFT_FORWARD_PCT{"RC", "Roda esquerda na frente (%)", "rc_esq_fr", 100, 0, 100};
    inline Parametro RC_TRIM_RIGHT_FORWARD_PCT{"RC", "Roda direita na frente (%)", "rc_dir_fr", 100, 0, 100};
    inline Parametro RC_TRIM_LEFT_REVERSE_PCT{"RC", "Roda esquerda na re (%)", "rc_esq_re", 100, 0, 100};
    inline Parametro RC_TRIM_RIGHT_REVERSE_PCT{"RC", "Roda direita na re (%)", "rc_dir_re", 100, 0, 100};

    // Macro de cada botão do controle. Para trocar, escreva o nome de outra
    // macro do macros.hpp. Para o botão não fazer nada, escreva SEM_MACRO.
    // Este robô tem arma: os botões que controlam a arma ficam com SEM_MACRO
    // (o build acusa erro se não ficarem).
    static constexpr BotaoMacro RC_MACROS[] = {
        {Botao::Quadrado, ABERTURA_FRENTINHO},  // quadrado (X no Xbox)
        {Botao::Triangulo, ABERTURA_FRENTINHO}, // triângulo (Y no Xbox)
        {Botao::Bola, SEM_MACRO},               // bola (B no Xbox): trava e destrava o auto-desarme da arma
        {Botao::L1, SEM_MACRO},                 // L1 (LB no Xbox)
        {Botao::R1, SEM_MACRO},                 // R1 (RB no Xbox)
        {Botao::SetaEsquerda, SEM_MACRO},       // seta esquerda
        {Botao::SetaDireita, SEM_MACRO},        // seta direita
        {Botao::SetaCima, SEM_MACRO},           // seta pra cima: abre a arma
        {Botao::SetaBaixo, SEM_MACRO},          // seta pra baixo: recolhe a arma
        {Botao::R3, SEM_MACRO},                 // R3 (apertar o analógico direito): recolhe a arma
    };

}
