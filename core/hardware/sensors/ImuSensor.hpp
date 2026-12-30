#pragma once
#include <Arduino.h>
#include <memory>

// Da lib da Seeed. Só o ImuSensor.cpp inclui o header dela: ele declara
// nomes globais soltos (ACC, GYRO, RANGE_3G, ODR_100...) que não devem vazar
// para quem usa o ImuSensor.
class BMI088;

/**
 * @class ImuSensor
 * @brief Driver do BMI088 (acelerômetro + giroscópio) por I2C, sobre a lib
 * Grove BMI088 da Seeed (MIT).
 *
 * O BMI088 são dois sensores no mesmo chip, cada um com o seu endereço I2C.
 * Por isso sobem e leem separados: o giroscópio pode ser lido bem mais rápido
 * que o acelerômetro.
 *
 * Endereços: acelerômetro 0x18 (SDO em GND) ou 0x19 (SDO em 3V3); giroscópio
 * 0x68 ou 0x69, do mesmo jeito.
 *
 * Usa o Wire global, que precisa estar iniciado (Wire.begin) antes do init.
 *
 * Eixos: os do chip. Com o chip virado pra cima, o Z aponta pra cima, então
 * girar no sentido anti-horário (visto de cima) dá Z positivo.
 *
 * Fundo de escala: 2000 °/s e 24 g, pensado pra pancada de sumô.
 * Taxa: giroscópio em 2000 Hz, acelerômetro em 400 Hz.
 *
 * Por que não a lib da Bolder Flight: não compila no ESP32. O core do ESP32
 * define OPEN_DRAIN como macro e ela usa o mesmo nome num enum.
 *
 * Só os envs que baixam a lib ([imu] no platformio.ini) compilam o
 * ImuSensor.cpp: fuego e fuego_sensores. Os outros robôs o excluem.
 */
class ImuSensor {
  public:
    static constexpr uint8_t ACCEL_ADDR_SDO_GND = 0x18;
    static constexpr uint8_t ACCEL_ADDR_SDO_VCC = 0x19;
    static constexpr uint8_t GYRO_ADDR_SDO_GND = 0x68;
    static constexpr uint8_t GYRO_ADDR_SDO_VCC = 0x69;

    static constexpr uint8_t ACCEL_CHIP_ID = 0x1E;
    static constexpr uint8_t GYRO_CHIP_ID = 0x0F;

    explicit ImuSensor(uint8_t accelAddr = ACCEL_ADDR_SDO_GND, uint8_t gyroAddr = GYRO_ADDR_SDO_GND);
    ~ImuSensor();

    /**
     * @brief Confere o ID, reseta, liga e configura o acelerômetro (~10 ms).
     * @return false se o ID lido não é o do BMI088 (ver accelChipId()).
     */
    bool initAccel();

    /**
     * @brief Confere o ID, reseta e configura o giroscópio (~40 ms).
     * @return false se o ID lido não é o do BMI088 (ver gyroChipId()).
     */
    bool initGyro();

    /**
     * @brief Depois do initGyro(): 400 Hz com filtro de 47 Hz, para quem lê
     * devagar. Com o filtro padrão (532 Hz), a vibração dos motores entra na
     * leitura como se fosse giro.
     */
    void filtrarGyro();

    // ID lido do registrador 0x00 de cada sensor: 0x1E / 0x0F se é o BMI088.
    // Outro valor aponta pra fiação ou pra outro chip no endereço.
    uint8_t accelChipId();
    uint8_t gyroChipId();

    // Uma leitura do I2C cada. Bloqueiam até os bytes chegarem.
    void readGyro();
    void readAccel();

    // Valores da última readGyro() / readAccel().
    float gyroX_dps() const {
        return _gyroDps[0];
    }
    float gyroY_dps() const {
        return _gyroDps[1];
    }
    float gyroZ_dps() const {
        return _gyroDps[2];
    }
    float accelX_mss() const {
        return _accelMss[0];
    }
    float accelY_mss() const {
        return _accelMss[1];
    }
    float accelZ_mss() const {
        return _accelMss[2];
    }

  private:
    std::unique_ptr<BMI088> _imu;
    float _gyroDps[3] = {0, 0, 0};
    float _accelMss[3] = {0, 0, 0};
};
