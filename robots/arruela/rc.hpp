#pragma once

// Arruela — pilotagem no modo RC.
namespace Config {

    static constexpr int MAX_THROTTLE = 100; // Velocidade Máxima (Pra Frente, Pra Trás)
    // Mistura do RC, a mesma do Briga (ver o fim do RCMode::run()).
    static constexpr int RC_PIVOT_LIMIT_PCT = 43;      // giro parado com o stick no fim (Briga: 110/255)
    static constexpr int RC_TURN_ATTENUATION_PCT = 90; // quanto a roda de dentro perde com o stick no fim
    static constexpr int RC_REVERSE_RIGHT_PCT = 100;   // roda direita na ré (Briga: 90, compensava o motor dele)

}
