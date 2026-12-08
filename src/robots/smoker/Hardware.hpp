#pragma once
#include "RobotTypes.hpp"

// Smoker — a máquina: pinos, motores, servos e sensores.
namespace Config {

    static constexpr int RIGHT_POS_PIN = 16;
    static constexpr int RIGHT_NEG_PIN = 17;
    static constexpr int LEFT_POS_PIN = 19;
    static constexpr int LEFT_NEG_PIN = 18;

    static constexpr int MAX_THROTTLE = 90;
    // Mistura do RC, igual à do Briga (ver RCMode::mixBriga()).
    static constexpr int RC_PIVOT_LIMIT_PCT = 43;      // giro parado com o stick no fim (Briga: 110/255)
    static constexpr int RC_TURN_ATTENUATION_PCT = 90; // quanto a roda de dentro perde com o stick no fim
    static constexpr int RC_REVERSE_RIGHT_PCT = 100;   // roda direita na ré (Briga: 90, compensava o motor dele)

    static constexpr int NUM_SERVOS = 2;

    // Os tres JS40F do arco frontal. Leitura digital direta no registrador,
    // entao qualquer GPIO serve — mas 5 e 15 sao strapping pins: se o sensor
    // segurar eles no nivel errado durante o boot, a placa nao sobe limpa.
    static constexpr int PIN_JS_ESQ = 5;
    static constexpr int PIN_JS_DIR = 14;
    static constexpr int PIN_JS_FRONT = 15;

    static constexpr int IR_DIR = 23;
    static constexpr int IR_ESQ = 27;
    static constexpr int IR_FRONT = 36;

    // Transistor na placa que liga a alimentação dos três JS40F. Precisa ir
    // pra HIGH o mais cedo possível no boot (ver main.cpp e SensorTest.cpp)
    // pra dar o máximo de tempo de estabilização antes de ler qualquer sensor.
    static constexpr int PIN_SENSOR_POWER = 25;

    // Os dois QRE1113 sao analogicos e ficam no ADC1 (34 e 39): o ADC2 nao
    // le com WiFi ligado.
    static constexpr uint8_t PIN_LINHA_ESQ = 34;
    static constexpr uint8_t PIN_LINHA_DIR = 39;

    // Limiares separados de proposito: os dois QRE nunca leem igual no mesmo
    // dojo. Calibre cada um pelo painel /sensors antes da luta.
    static constexpr uint16_t LINHA_THRESHOLD_ESQ = 3000;
    static constexpr uint16_t LINHA_THRESHOLD_DIR = 3000;

    static constexpr int PIN_STATUS_LED = 33;
    static constexpr int STATUS_LED_COUNT = 5;

    // Cada linha { } é um servo físico!
    static constexpr ServoConfig SERVOS[] = {
        // MG90 360 (rotação contínua): os dois números não são ângulo, são
        // velocidade/sentido (90 = parado), e o quanto a peça anda é o tempo
        // de giro. Formato: {pino, recolhe, arma, tipo, ms armando, ms recolhendo}.
        // Recolhe e arma ficam um de cada lado do neutro (~95), à mesma
        // distância: é isso que faz o desarmar voltar o que o armar andou.
        {26, 120, 60, ServoKind::Continuous, 800, 250},
        // Sentidos espelhados do servo do 26 (montado do lado oposto) —
        // ainda não conferido na peça, nem os tempos.
        {32, 60, 120, ServoKind::Continuous, 800, 250},
    };

}
