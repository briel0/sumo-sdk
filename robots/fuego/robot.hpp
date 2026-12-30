#pragma once
#include "ImuSensor.hpp"
#include "Parametros.hpp"
#include "RobotTypes.hpp"

// Fuego — a máquina: motores, giroscópio (BMI088) e dois sensores de linha.
// Sem sensor de adversário e sem arma.
namespace Config {

    static constexpr const char *ROBOT_NAME = "Fuego";

    // Os mesmos pinos do Fuego antigo (perfil removido no ca46545).
    static constexpr int RIGHT_POS_PIN = 16;
    static constexpr int RIGHT_NEG_PIN = 17;
    static constexpr int LEFT_POS_PIN = 19;
    static constexpr int LEFT_NEG_PIN = 18;

    static constexpr int NUM_SERVOS = 0;

    // Dois QRE1113 analógicos no ADC1. Linha branca = ADC ABAIXO do limiar.
    static constexpr uint8_t PIN_LINHA_ESQ = 34;
    static constexpr uint8_t PIN_LINHA_DIR = 39;
    inline Parametro LINHA_THRESHOLD_ESQ{"Linha", "Limiar da linha esquerda (ADC)", "lin_esq", 3800, 0, 4095};
    inline Parametro LINHA_THRESHOLD_DIR{"Linha", "Limiar da linha direita (ADC)", "lin_dir", 3800, 0, 4095};

    // Sem transistor de alimentação dos sensores.
    static constexpr int PIN_SENSOR_POWER = -1;

    static constexpr int PIN_STATUS_LED = 33;
    static constexpr int STATUS_LED_COUNT = 5;

    // Cada linha { } é um servo físico!
    static constexpr ServoConfig SERVOS[] = {};

    // BMI088 no I2C padrão do ESP32 (o main_auto.cpp já sobe o Wire nesses
    // pinos).
    static constexpr int PIN_IMU_SDA = 21;
    static constexpr int PIN_IMU_SCL = 22;

    // Endereços I2C: dependem do pino SDO do módulo. No Fuego o SDO não está
    // no GND, fica em nível alto pelo resistor da placa: 0x19 e 0x69 (com
    // SDO no GND seriam 0x18 e 0x68). Confirmado pela varredura do
    // fuego_sensores. Se o SDO for pro GND, troque pelos *_SDO_GND.
    static constexpr uint8_t IMU_ACCEL_ADDR = ImuSensor::ACCEL_ADDR_SDO_VCC;
    static constexpr uint8_t IMU_GYRO_ADDR = ImuSensor::GYRO_ADDR_SDO_VCC;

    // Sinal do eixo Z. Chip pra cima: girar no anti-horário (visto de cima) dá
    // Z positivo, então false. Chip pra baixo: true.
    // TODO(montagem): conferir com o robô montado. No site, na leitura de
    // sensores, gire o robô à mão no anti-horário: "Giro Z (dps)" tem que ficar
    // positivo. Sinal trocado faz o giro fugir do alvo até o tempo máximo.
    static constexpr bool IMU_INVERTIDO = false;

    // Controle do giro e do rumo, usado pelo AUTO e pelo RC. O que cada um faz
    // está no auto.hpp e em docs/fuego-calibracao.md.
    inline Parametro GIRO_KP{"Giro", "Kp (decimos de % por grau)", "giro_kp", 12, 1, 200};
    // Em milésimos de % por grau/s: 60 = 6% a menos a cada 100 graus/s.
    inline Parametro GIRO_KD{"Giro", "Kd (milesimos de % por grau/s)", "giro_kd", 175, 0, 500};
    inline Parametro GIRO_VEL_MAX{"Giro", "Velocidade maxima (%)", "giro_vmax", 100, 0, 100};
    // Piso: abaixo disso o robô não sai do lugar. Depende do motor e do dohyo.
    inline Parametro GIRO_VEL_MIN{"Giro", "Velocidade minima (%)", "giro_vmin", 30, 0, 100};
    // 0 desliga a correção de rumo nas retas.
    inline Parametro ANDAR_KP_RUMO{"Andar", "Kp do rumo (decimos de % por grau)", "and_kp", 30, 0, 200};

}
