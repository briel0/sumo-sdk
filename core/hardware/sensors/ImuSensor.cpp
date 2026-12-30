#include "ImuSensor.hpp"
#include <BMI088.h>

// A lib devolve a aceleração em mg.
static constexpr float MG_PARA_MSS = 9.80665f / 1000.0f;

ImuSensor::ImuSensor(uint8_t accelAddr, uint8_t gyroAddr) : _imu(new BMI088(accelAddr, gyroAddr)) {}

// Aqui e não no header: o unique_ptr precisa ver o BMI088 completo pra apagar.
ImuSensor::~ImuSensor() = default;

uint8_t ImuSensor::accelChipId() {
    return _imu->getAccID();
}

uint8_t ImuSensor::gyroChipId() {
    return _imu->getGyroID();
}

bool ImuSensor::initAccel() {
    if(accelChipId() != ACCEL_CHIP_ID) {
        return false;
    }
    _imu->resetAcc();
    delay(2); // datasheet: >= 1 ms depois do soft reset
    // Liga primeiro: o acelerômetro sai do reset desligado (suspend).
    _imu->setAccPoweMode(ACC_ACTIVE);
    delay(5);
    _imu->setAccScaleRange(RANGE_24G);
    _imu->setAccOutputDataRate(ODR_400);
    return true;
}

bool ImuSensor::initGyro() {
    if(gyroChipId() != GYRO_CHIP_ID) {
        return false;
    }
    _imu->resetGyro();
    delay(35); // datasheet: 30 ms até o giroscópio voltar do reset
    _imu->setGyroScaleRange(RANGE_2000);
    _imu->setGyroOutputDataRate(ODR_2000_BW_532);
    _imu->setGyroPoweMode(GYRO_NORMAL);
    return true;
}

void ImuSensor::filtrarGyro() {
    _imu->setGyroOutputDataRate(ODR_400_BW_47);
}

void ImuSensor::readGyro() {
    _imu->getGyroscope(&_gyroDps[0], &_gyroDps[1], &_gyroDps[2]);
}

void ImuSensor::readAccel() {
    float mg[3];
    _imu->getAcceleration(&mg[0], &mg[1], &mg[2]);
    for(int i = 0; i < 3; i++) {
        _accelMss[i] = mg[i] * MG_PARA_MSS;
    }
}
