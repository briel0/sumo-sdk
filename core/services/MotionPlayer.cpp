#include "MotionPlayer.hpp"
#include "Drive.hpp"
#include <Arduino.h>

void MotionPlayer::play(const MotionSequence &seq, int distancePercent, unsigned long startDelayMs) {
    const bool empty = seq.numSteps <= 0 || seq.steps == nullptr;

    // Macro vazia = "sem saque". Sem espera inicial nem chega a tocar: o AutoMode
    // ve isPlaying() falso no primeiro frame e cai direto no combate.
    if(empty && startDelayMs == 0) {
        _sequence = {nullptr, 0};
        _active = false;
        Serial.println("[MACRO] Vazia. Pulando saque cego.");
        return;
    }

    _sequence = empty ? MotionSequence{nullptr, 0} : seq;
    _distancePercent = distancePercent;
    _startDelayMs = startDelayMs;
    _currentStep = 0;
    _playStartTime = millis();
    _stepStartTime = _playStartTime;
    _active = true;
    Serial.printf("[MACRO] Iniciada. %d passos, espera inicial de %lums.\n", _sequence.numSteps, startDelayMs);
}

void MotionPlayer::update(Drive &drive) {
    if(!_active)
        return;

    // Espera inicial: parado ate o tempo passar. So entao o primeiro passo
    // comeca a contar.
    if(_startDelayMs > 0) {
        if(millis() - _playStartTime < _startDelayMs) {
            drive.setSpeed(0, 0);
            return;
        }
        _startDelayMs = 0;
        _stepStartTime = millis();

        if(_sequence.numSteps <= 0) {
            _active = false; // Macro vazia: era so a espera
            Serial.println("[MACRO] Espera inicial finalizada. Sem saque.");
            return;
        }
    }

    unsigned long elapsed = millis() - _stepStartTime;
    const MotionStep &step = _sequence.steps[_currentStep];

    unsigned long duration = step.durationMs;
    if(step.scalesWithDistance) {
        duration = duration * _distancePercent / 100;
    }

    if(elapsed < duration) {
        // Ainda estamos dentro do tempo deste passo
        drive.setSpeed(step.leftSpeed, step.rightSpeed);
    }
    else {
        // Acabou o tempo do passo atual, avança para o próximo!
        _currentStep++;

        if(_currentStep >= _sequence.numSteps) {
            _active = false;         // A macro inteira acabou
            drive.setSpeed(0, 0); // Zera o PWM para garantir estado limpo ao devolver o controle
            Serial.println("[MACRO] Finalizada. Controle restaurado.");
        }
        else {
            _stepStartTime = millis();
        }
    }
}