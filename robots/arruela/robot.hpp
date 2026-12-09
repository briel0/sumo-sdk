#pragma once
#include "Parametros.hpp"
#include "RobotTypes.hpp"

// Arruela — a máquina: pinos, motores, servos e sensores.
namespace Config {

    static constexpr const char *ROBOT_NAME = "Arruela";

    static constexpr int RIGHT_POS_PIN = 19;
    static constexpr int RIGHT_NEG_PIN = 18;
    static constexpr int LEFT_POS_PIN = 16;
    static constexpr int LEFT_NEG_PIN = 17;

    static constexpr int NUM_SERVOS = 0;

    static constexpr int PIN_JS_ESQ = 27;
    static constexpr int PIN_JS_DIR = 14;
    static constexpr int PIN_JS_FRONT = 4;

    // Transistor na placa que liga a alimentação dos três JS40F. Precisa ir
    // pra HIGH o mais cedo possível no boot (ver main_auto.cpp) pra dar o máximo
    // de tempo de estabilização antes de ler qualquer sensor.
    static constexpr int PIN_SENSOR_POWER = 25;

    // Os dois QRE1113 (linha, analogico), usados pela fuga de borda do
    // ArruelaAuto.
    // ATENCAO: 26 e ADC2, que morre com WiFi ligado. O painel hoje e BLE (sem
    // WiFi), entao le normal; se o WiFi voltar, mover pro ADC1 (32-39). O 32
    // ja e ADC1.
    static constexpr uint8_t PIN_LINHA_ESQ = 26;
    static constexpr uint8_t PIN_LINHA_DIR = 32;

    // Limiares separados de proposito: os dois QRE nunca leem igual no mesmo
    // dojo. Calibre cada um na bancada antes da luta.
    inline Parametro LINHA_THRESHOLD_ESQ{"Linha", "Limiar da linha esquerda (ADC)", "lin_esq", 1000, 0, 4095};
    inline Parametro LINHA_THRESHOLD_DIR{"Linha", "Limiar da linha direita (ADC)", "lin_dir", 1000, 0, 4095};

    static constexpr int PIN_STATUS_LED = 33;
    static constexpr int STATUS_LED_COUNT = 5;

    // Cada linha { } é um servo físico!
    static constexpr ServoConfig SERVOS[] = {};

}
