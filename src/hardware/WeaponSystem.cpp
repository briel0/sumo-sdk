#include "WeaponSystem.hpp"
#include "ContinuousServoMechanism.hpp"
#include "RobotTypes.hpp"
#include "ServoMechanism.hpp"
#include <Arduino.h>

void WeaponSystem::init() {
    for(int i = 0; i < _servoCount; i++) {
        if(_servos[i] != nullptr) {
            _servos[i]->init();
        }
    }
}

void WeaponSystem::addServo(Mechanism *servo) {
    if(_servoCount < MAX && servo != nullptr) {
        _servos[_servoCount] = servo;
        _servoCount++;
    }
}

void WeaponSystem::addServo(const ServoConfig &config) {
    if(config.kind == ServoKind::Continuous) {
        addServo(new ContinuousServoMechanism(config.pin, config.retractAngle, config.deployAngle, config.retractMs,
                                              config.deployMs));
    }
    else {
        addServo(new ServoMechanism(config.pin, config.retractAngle, config.deployAngle));
    }
}

void WeaponSystem::deploy() {
    if(_deployed) {
        return;
    }
    deployAll();
    _deployed = true;
}

void WeaponSystem::retract() {
    if(!_deployed) {
        return;
    }
    retractAll();
    _deployed = false;
}

void WeaponSystem::update() {
    for(int i = 0; i < _servoCount; i++) {
        if(_servos[i] != nullptr) {
            _servos[i]->update();
        }
    }
}

void WeaponSystem::deployAll() {
    for(int i = 0; i < _servoCount; i++) {
        if(_servos[i] != nullptr) {
            _servos[i]->deploy();
        }
    }
}

void WeaponSystem::retractAll() {
    for(int i = 0; i < _servoCount; i++) {
        if(_servos[i] != nullptr) {
            _servos[i]->retract();
        }
    }
}
