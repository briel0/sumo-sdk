#include "BenchPanel.hpp"
#include "Parametros.hpp"
#include <Arduino.h>

// getSensorStatusJSON() é caro (heap e I2C bloqueante): o painel não precisa
// de mais que ~7 leituras por segundo (ver docs/decisoes.md).
static constexpr unsigned long INTERVALO_READOUT_MS = 150;

// Velocidade do TESTE MOTORES, ajustável pelo site (aba AJUSTES). Também é o
// jeito mais rápido de conferir que os ajustes chegam no robô: com o teste
// rodando, mude o valor e as rodas mudam na volta seguinte.
Parametro VEL_TESTE_MOTOR{"Bancada", "Velocidade do teste de motores (%)", "bench_vel", 100, 0, 100};

// Frente, ré, pivô pra direita, pivô pra esquerda — nessa ordem pra separar
// os dois defeitos que POLARIDADE MOTORES corrige: os dois primeiros passos
// mostram motor invertido (gira ao contrário do comandado); os dois últimos
// mostram lado trocado (pivota pro lado errado). Por bem pouco tempo, porque a
// 100% (o padrão, que deixa a inversão mais óbvia) o robô desloca rápido numa
// bancada. Montado a cada volta, com a velocidade da hora.
static MotionSequence montarTesteMotor(MotionStep (&passos)[8]) {
    const int v = VEL_TESTE_MOTOR;
    const MotionStep sequencia[8] = {
        {v, v, 150, false},   // frente
        {0, 0, 300, false},
        {-v, -v, 150, false}, // ré
        {0, 0, 300, false},
        {v, -v, 150, false},  // pivô pra direita
        {0, 0, 300, false},
        {-v, v, 150, false},  // pivô pra esquerda
        {0, 0, 300, false},
    };
    for(int i = 0; i < 8; i++) {
        passos[i] = sequencia[i];
    }
    return {passos, 8};
}

void BenchPanel::begin() {
    const size_t quantos = min(_strategy.numTestes(), (size_t)MAX_TESTES);
    for(size_t i = 0; i < quantos; i++) {
        _nomesTestes[i] = _strategy.nomeTeste(i);
    }
    _server.setTestNames(_nomesTestes, quantos);
    _server.setRobotTestCallback([this](bool iniciar, uint8_t indice) {
        if(iniciar) {
            _testePedido = indice;
            _pedidoParar = false;
            _pedidoIniciar = true;
        }
        else {
            _pedidoParar = true;
        }
    });
    if(_strategy.aceitaRota()) {
        _server.setRouteCallback([this](const TrechoRota *trechos, size_t quantos) {
            memcpy(_rota, trechos, quantos * sizeof(TrechoRota));
            _trechosRota = quantos;
            _rotaNova = true;
        });
    }
    _boot = esp_random();
    publishTestResult("");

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
    // main_auto.cpp), então nunca saem de escopo.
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
    // Ler sensor durante um teste atrapalharia o compasso dele.
    if(_testingSensor && !_testingRobot) {
        _strategy.amostrarSensores();
    }
    if(_testingSensor && !_testingRobot && millis() - _lastReadoutMs >= INTERVALO_READOUT_MS) {
        _lastReadoutMs = millis();
        _server.setTestReadout(_strategy.getSensorStatusJSON());
    }
}

void BenchPanel::publishTestResult(const String &campos) {
    String json = "{\"boot\":" + String(_boot) + ",\"seq\":" + String(_seq) + ",\"teste\":" + String(_testeAtual) +
                  ",\"campos\":[" + campos + "]}";
    if(json.length() > 511) {
        Serial.printf("[AUTO] AVISO: resultado do teste com %u bytes nao cabe no BLE.\n", json.length());
        json = "{\"boot\":" + String(_boot) + ",\"seq\":" + String(_seq) + ",\"teste\":" + String(_testeAtual) +
               ",\"campos\":[[\"erro\",\"resultado grande demais\"]]}";
    }
    _server.setTestResult(json);
}

void BenchPanel::finishRobotTest() {
    String campos;
    _strategy.finalizarTeste(campos);
    _testingRobot = false;
    _seq++;
    publishTestResult(campos);
    _drive.setSpeed(0, 0);
}

void BenchPanel::stopRobotTest() {
    _pedidoIniciar = false;
    _pedidoParar = false;
    if(_testingRobot) {
        _strategy.pararTeste();
        finishRobotTest();
    }
}

void BenchPanel::runRobotTest() {
    if(_pedidoParar) {
        stopRobotTest();
        return;
    }
    if(!_strategy.rodarTeste()) {
        finishRobotTest();
    }
}

void BenchPanel::aplicarRota() {
    // Com teste rodando ela espera, pra não mudar no meio do percurso.
    if(_rotaNova && !_testingRobot) {
        _rotaNova = false;
        _strategy.definirRota(_rota, _trechosRota);
    }
}

void BenchPanel::runMotionTests() {
    // Antes do pedido de iniciar: o site manda a rota e logo depois o teste.
    aplicarRota();
    if(_pedidoIniciar) {
        stopRobotTest(); // também consome o pedido
        _testingMotor = false;
        _testingMacro = false;
        _player.stop();
        _drive.setSpeed(0, 0);
        _testeAtual = _testePedido;
        _testingRobot = true;
        _strategy.iniciarTeste(_testeAtual);
        return;
    }
    // Disparar macro ou teste de motores encerra o teste do robô.
    if(_testingRobot && !_startMacroTest && !_testingMotor) {
        runRobotTest();
        return;
    }
    // Só quando há teste: chamar à toa apagaria um pedido que a task do
    // Bluedroid acabou de fazer.
    if(_testingRobot) {
        stopRobotTest();
    }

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
            _player.play(montarTesteMotor(_passosTesteMotor));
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
