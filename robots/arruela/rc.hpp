#pragma once

// Arruela — pilotagem no modo RC.
namespace Config {

    static constexpr int MAX_THROTTLE = 100; // Velocidade Máxima (Pra Frente, Pra Trás)
    // Mistura do RC, a mesma do Briga (ver o fim do RCMode::run()).
    static constexpr int RC_PIVOT_LIMIT_PCT = 43;      // giro parado com o stick no fim (Briga: 110/255)
    static constexpr int RC_TURN_ATTENUATION_PCT = 90; // quanto a roda de dentro perde com o stick no fim

    // Ajuste de cada roda, para o robô andar reto com motores desiguais: quanto
    // (em %) aquela roda recebe naquele sentido. 100 = sem ajuste; 90 = a roda
    // gira a 90% do que giraria. Vale antes da curva. (Briga: direita na ré 90.)
    static constexpr int RC_TRIM_LEFT_FORWARD_PCT = 100;
    static constexpr int RC_TRIM_RIGHT_FORWARD_PCT = 100;
    static constexpr int RC_TRIM_LEFT_REVERSE_PCT = 100;
    static constexpr int RC_TRIM_RIGHT_REVERSE_PCT = 100;

}
