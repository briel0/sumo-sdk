#pragma once
#include "RobotTypes.hpp"

// Caipora — a máquina: pinos, motores, servos e sensores.
namespace Config {

    static constexpr int RIGHT_POS_PIN = 16;
    static constexpr int RIGHT_NEG_PIN = 17;
    static constexpr int LEFT_POS_PIN = 18;
    static constexpr int LEFT_NEG_PIN = 19;

    static constexpr int MAX_THROTTLE = 100;
    // Mistura do RC, igual à do Briga (ver RCMode::mixBriga()).
    static constexpr int RC_PIVOT_LIMIT_PCT = 43;      // giro parado com o stick no fim (Briga: 110/255)
    static constexpr int RC_TURN_ATTENUATION_PCT = 90; // quanto a roda de dentro perde com o stick no fim
    static constexpr int RC_REVERSE_RIGHT_PCT = 100;   // roda direita na ré (Briga: 90, compensava o motor dele)

    static constexpr int NUM_SERVOS = 1;

    static constexpr int PIN_JS_ESQ = 32;
    static constexpr int PIN_JS_DIR = 33;
    static constexpr int PIN_JS_FRONT = 34;

    static constexpr uint8_t PIN_LINHA_ESQ = 34;
    static constexpr uint8_t PIN_LINHA_DIR = 35;

    // Sem transistor de alimentação dos sensores nesta placa.
    static constexpr int PIN_SENSOR_POWER = -1;

    static constexpr int PIN_STATUS_LED = 33;
    static constexpr int STATUS_LED_COUNT = 5;

    // Cada linha { } é um servo físico!
    static constexpr ServoConfig SERVOS[] = {
        {23, 80, 150}, // Pino 23 | Começa em 80° | Arma em 145°
    };

}
