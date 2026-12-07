#pragma once
#include "BleConfigServer.hpp"
#include "CombatStrategy.hpp"
#include "Drive.hpp"
#include "MotionPlayer.hpp"
#include "RobotTypes.hpp"
#include "StatusLED.hpp"
#include "WeaponSystem.hpp"

class AutoMode {
  public:
    AutoMode(Drive &drive, WeaponSystem &weapons, StatusLed &statusLed, CombatStrategy &strategy)
        : _drive(drive), _weapons(weapons), _statusLed(statusLed), _strategy(strategy) {}

    void init();
    void run(bool irStart, bool irReady);

  private:
    enum class State {
        SelectingStrategy,
        DisconnectingRadio,
        Ready,
        Opening,
        Fighting,
    };

    Drive &_drive;
    WeaponSystem &_weapons;
    StatusLed &_statusLed;
    CombatStrategy &_strategy;

    State _state = State::SelectingStrategy;
    MotionPlayer _player;
    BleConfigServer _configServer;
    AutoStrategy _config;

    void showStatus(bool irStart, bool irReady);
    void runOpening();

    bool _readyReceived = false;
    bool _testingMacro = false;
    bool _testingMotor = false;
    bool _testingSensor = false;
    bool _startMacroTest = false;
    bool _weaponCommandPending = false;
    bool _weaponCommandArm = false;
    MotionSequence _macroToTest;
    unsigned int _shutdownStartMs = 0;
    unsigned long _lastReadoutMs = 0;
};
