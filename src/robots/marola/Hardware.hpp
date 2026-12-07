#pragma once
#include "RobotTypes.hpp"

// Marola — a máquina: pinos, motores, servos e sensores.
namespace Config {

    static constexpr int RIGHT_POS_PIN = 19;
    static constexpr int RIGHT_NEG_PIN = 18;
    static constexpr int LEFT_POS_PIN = 17;
    static constexpr int LEFT_NEG_PIN = 16;

    static constexpr int MAX_THROTTLE = 100;
    static constexpr int TURN_COEFFICIENT = 98;
    static constexpr int PIVOT_COEFFICIENT = 95;

    static constexpr int NUM_SERVOS = 1;

    static constexpr int PIN_LDR_ESQ = 34;
    static constexpr int PIN_LDR_DIR = 36;
    static constexpr int PIN_LDR_FRONT = 39;

    // Transistor na placa que liga a alimentação dos sensores (mesma placa
    // do Arruela, por isso o nome PIN_JS_POWER mesmo sem JS40F aqui). Precisa
    // ir pra HIGH o mais cedo possível no boot (ver main.cpp) pra dar o
    // máximo de tempo de estabilização antes de ler qualquer sensor.
    static constexpr int PIN_JS_POWER = 25;

    static constexpr uint8_t PIN_LINHA_ESQ = 15;
    static constexpr uint8_t PIN_LINHA_DIR = 14;
    static constexpr uint16_t LINHA_THRESHOLD_ESQ = 1000;
    static constexpr uint16_t LINHA_THRESHOLD_DIR = 1000;

    static constexpr int PIN_STATUS_LED = 33;
    static constexpr int STATUS_LED_COUNT = 5;

    // Cada linha { } é um servo físico!
    static constexpr ServoConfig SERVOS[] = {
        {26, 100, 15}, // Pino 22 | Começa em 15° | Arma em 120°
    };

}
