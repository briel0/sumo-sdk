#pragma once
#include "BleConfigServer.hpp"
#include "CombatStrategy.hpp"
#include "Drive.hpp"
#include "MotionPlayer.hpp"
#include "RobotTypes.hpp"
#include "WeaponSystem.hpp"

/**
    @class BenchPanel
    @brief Os botões de bancada do site: testar macro, testar motores, ler
    sensores, armar/desarmar e ciclar a polaridade dos motores.

    Usa o mesmo BleConfigServer e o mesmo MotionPlayer do AutoMode — só
    existe enquanto o robô ainda está escolhendo a estratégia, antes de o
    rádio morrer.
*/
class BenchPanel {
  public:
    BenchPanel(BleConfigServer &server, MotionPlayer &player, Drive &drive, WeaponSystem &weapons,
               CombatStrategy &strategy)
        : _server(server), _player(player), _drive(drive), _weapons(weapons), _strategy(strategy) {}

    // Registra os callbacks no servidor. Chamar antes de server.begin().
    void begin();

    // Armar/desarmar pedido pelo site. Vale em qualquer estado do AutoMode:
    // é um override manual, não faz parte da máquina de estados do combate.
    void applyWeaponCommand();

    // Chamar antes de server.update(), pra leitura sair no mesmo frame.
    void publishSensorReadout();

    // Chamar depois de server.update(). Dono dos motores enquanto o robô
    // escolhe a estratégia: toca o teste pedido ou deixa o robô parado.
    void runMotionTests();

  private:
    BleConfigServer &_server;
    MotionPlayer &_player;
    Drive &_drive;
    WeaponSystem &_weapons;
    CombatStrategy &_strategy;

    // Escritos pela task do Bluedroid (callbacks), lidos no loop.
    bool _testingMacro = false;
    bool _testingMotor = false;
    // Passos do TESTE MOTORES. O MotionPlayer guarda só o ponteiro, então os
    // passos precisam viver aqui enquanto o teste toca.
    MotionStep _passosTesteMotor[8];
    bool _testingSensor = false;
    bool _startMacroTest = false;
    bool _weaponCommandPending = false;
    bool _weaponCommandArm = false;
    MotionSequence _macroToTest;
    unsigned long _lastReadoutMs = 0;
};
