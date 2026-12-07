#include "BenchPanel.hpp"
#include <Arduino.h>

// O readout do painel é ESPAÇADO de propósito. getSensorStatusJSON() é caro:
// monta String no heap e, na Arruela, faz uma leitura I2C do VL53L0X que
// BLOQUEIA até sair amostra nova (dezenas de ms, até 500 no timeout). Chamando
// todo frame, o loop trava nesse I2C e o servidor deixa de responder ao
// celular. A HUD não precisa de mais que ~7 amostras por segundo.
static constexpr unsigned long INTERVALO_READOUT_MS = 150;

// Frente, ré, pivô pra direita, pivô pra esquerda — nessa ordem pra separar
// os dois defeitos que POLARIDADE MOTORES corrige: os dois primeiros passos
// mostram motor invertido (gira ao contrário do comandado); os dois últimos
// mostram lado trocado (pivota pro lado errado). Tudo a 100 PWM (potência
// máxima deixa a inversão mais óbvia) e por bem pouco tempo, já que 100 PWM
// desloca rápido o robô numa bancada.
static const MotionSequence MACRO_TESTE_MOTOR = MACRO(
    {100, 100, 150},   // frente
    {0, 0, 300},
    {-100, -100, 150}, // ré
    {0, 0, 300},
    {100, -100, 150},  // pivô pra direita
    {0, 0, 300},
    {-100, 100, 150},  // pivô pra esquerda
    {0, 0, 300}
);

void BenchPanel::begin() {
    _server.setMacroTestCallback([this](MotionSequence seq) {
        _macroToTest = seq;
        _startMacroTest = true;
    });

    _server.setMotorTestCallback([this](bool active) { _testingMotor = active; });

    _server.setSensorTestCallback([this](bool active) { _testingSensor = active; });

    _server.setWeaponCallback([this](bool arm) {
        _weaponCommandArm = arm;
        _weaponCommandPending = true;
    });

    // this é seguro de capturar: o painel e o _drive são globais (ver
    // main.cpp), então nunca saem de escopo.
    _server.setMotorPolarityCallback([this]() {
        uint8_t idx = _drive.cyclePolarity();
        Serial.printf("[AUTO] Polaridade dos motores -> config #%u\n", idx);
        return idx;
    });
}

void BenchPanel::applyWeaponCommand() {
    // Aplica aqui, fora da task do Bluedroid que recebeu o WRITE.
    if(!_weaponCommandPending) {
        return;
    }
    _weaponCommandPending = false;
    if(_weaponCommandArm) {
        _weapons.deploy();
    }
    else {
        _weapons.retract();
    }
}

void BenchPanel::publishSensorReadout() {
    if(_testingSensor && millis() - _lastReadoutMs >= INTERVALO_READOUT_MS) {
        _lastReadoutMs = millis();
        _server.setTestReadout(_strategy.getSensorStatusJSON());
    }
}

void BenchPanel::runMotionTests() {
    if(_startMacroTest) {
        _startMacroTest = false;
        _testingMacro = true;
        _testingMotor = false;
        _player.play(_macroToTest);
    }

    if(_testingMotor) {
        if(_player.isPlaying()) {
            _player.update(_drive);
        }
        else {
            _player.play(MACRO_TESTE_MOTOR);
        }
    }
    else if(_testingMacro) {
        if(_player.isPlaying()) {
            _player.update(_drive);
        }
        else {
            _drive.setSpeed(0, 0);
            _testingMacro = false;
        }
    }
    else {
        if(_player.isPlaying()) {
            _player.stop();
        }
        _drive.setSpeed(0, 0);
    }
}
