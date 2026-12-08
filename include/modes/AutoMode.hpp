#pragma once
#include "BenchPanel.hpp"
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
        : _drive(drive), _weapons(weapons), _statusLed(statusLed), _strategy(strategy),
          _bench(_configServer, _player, drive, weapons, strategy) {}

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
    BenchPanel _bench;

    void showStatus(bool irStart, bool irReady);
    void runOpening();

    bool _readyReceived = false;
    unsigned int _shutdownStartMs = 0;
};
