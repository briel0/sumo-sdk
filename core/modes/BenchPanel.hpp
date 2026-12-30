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
    sensores, armar/desarmar, ciclar a polaridade dos motores e rodar os
    testes próprios do robô (CombatStrategy).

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
    // Entrega à estratégia a rota que chegou pelo BLE, se houver.
    void aplicarRota();

    // Encerra o teste do robô, se houver um. O AutoMode chama quando a
    // estratégia chega: daí em diante ninguém mais chamaria o runMotionTests().
    void stopRobotTest();

  private:
    static constexpr size_t MAX_TESTES = 8;

    void runRobotTest();
    void finishRobotTest();
    void publishTestResult(const String &campos);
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

    const char *_nomesTestes[MAX_TESTES] = {};
    // Pedidos escritos pela task do Bluedroid, lidos no loop.
    volatile bool _pedidoIniciar = false;
    volatile bool _pedidoParar = false;
    volatile uint8_t _testePedido = 0;
    TrechoRota _rota[MAX_TRECHOS_ROTA] = {};
    size_t _trechosRota = 0;
    volatile bool _rotaNova = false;
    bool _testingRobot = false;
    uint8_t _testeAtual = 0;
    // Muda a cada boot: é por ele que o site sabe que o robô reiniciou e
    // limpa o histórico.
    uint32_t _boot = 0;
    // Quantos testes terminaram neste boot.
    uint32_t _seq = 0;
};
