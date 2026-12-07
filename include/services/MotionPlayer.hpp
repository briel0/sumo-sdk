#pragma once
#include "RobotTypes.hpp"

class Drive;

class MotionPlayer {
  public:
    // distancePercent estica/encurta só os passos com scalesWithDistance
    // (100 = tempo original). startDelayMs segura os motores parados antes do
    // primeiro passo — vale até pra macro vazia, que aí só espera.
    void play(const MotionSequence &seq, int distancePercent = 100, unsigned long startDelayMs = 0);
    void update(Drive &drive);

    bool isPlaying() const {
        return _active;
    }
    void stop() {
        _active = false;
    }

  private:
    MotionSequence _sequence = {nullptr, 0};
    int _currentStep = 0;
    int _distancePercent = 100;
    unsigned long _startDelayMs = 0; // 0 = já passou (ou nunca teve) a espera inicial
    unsigned long _playStartTime = 0;
    unsigned long _stepStartTime = 0;
    bool _active = false;
};