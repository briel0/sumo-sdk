#pragma once
#include "RobotTypes.hpp"
#include <Arduino.h> // String — RobotTypes.hpp não traz Arduino.h, precisa explícito
#include <functional>

// Servidor de configuração do site por BLE (Bluedroid): uma characteristic,
// 1 byte de comando por WRITE, resposta pronta pro READ seguinte. A tabela
// de comandos está no .cpp; o porquê do Bluedroid e das duas tasks, em
// docs/decisoes.md.
class BleConfigServer {
  public:
    BleConfigServer() = default;

    void begin();
    void shutdown();
    void update();

    bool consumePayload(AutoStrategy &outStrategy);

    // Testes de bancada do robô, para o perfil do site. Chamar antes do
    // begin(). O vetor precisa continuar vivo.
    void setTestNames(const char *const *nomes, size_t quantos) {
        _testNames = nomes;
        _numTests = quantos;
    }

    // true = iniciar o teste de índice i, false = parar.
    void setRobotTestCallback(std::function<void(bool, uint8_t)> cb) {
        _robotTestCallback = cb;
    }

    // Rota desenhada no site. Só registre em robô que aceita rota: é o que põe
    // "has_route" no perfil. Chamar antes do begin().
    void setRouteCallback(std::function<void(const TrechoRota *, size_t)> cb) {
        _routeCallback = cb;
    }

    // Último resultado de teste. Mesma proteção do setTestReadout().
    void setTestResult(const String &json);

    // Definido no .cpp (não inline): protege a escrita com a mesma seção
    // crítica que a leitura em handleWrite() usa — a leitura roda na task
    // do Bluedroid, diferente da task do loop() que chama isso, e String
    // não é thread-safe.
    void setTestReadout(const String &json);

    void setMacroTestCallback(std::function<void(MotionSequence)> cb) {
        _macroTestCallback = cb;
    }

    void setMotorTestCallback(std::function<void(bool)> cb) {
        _motorTestCallback = cb;
    }

    void setSensorTestCallback(std::function<void(bool)> cb) {
        _sensorTestCallback = cb;
    }

    // true = armar (deploy), false = desarmar (retract). Comando de bancada,
    // independente da estratégia de arme automático em combate.
    void setWeaponCallback(std::function<void(bool)> cb) {
        _weaponCallback = cb;
    }

    // Avança pra próxima config de polaridade e devolve o índice novo (0-7).
    // Roda direto na task do Bluedroid, sem flag (ver docs/decisoes.md).
    void setMotorPolarityCallback(std::function<uint8_t()> cb) {
        _motorPolarityCallback = cb;
    }

    // Chamado pelo callback de WRITE da characteristic (classe interna do
    // .cpp) — público porque quem chama não é membro de BleConfigServer,
    // é um BLECharacteristicCallbacks separado que guarda um ponteiro pra
    // essa instância. Ver BleConfigServerCallbacks no .cpp.
    void handleWrite(class BLECharacteristic *characteristic);

  private:
    class BLECharacteristic *_characteristic = nullptr;

    // Perfil que o site lê (CMD_GET_PROFILE*), montado no begin() a partir
    // do ABERTURAS e do BUSCAS do robô.
    String _profileJson;

    // Lista de parâmetros que o site lê (CMD_GET_PARAMS_CHUNK), refeita a
    // cada leitura que começa do zero.
    String _paramsJson;

    std::function<void(MotionSequence)> _macroTestCallback = nullptr;
    std::function<void(bool)> _motorTestCallback = nullptr;
    std::function<void(bool)> _sensorTestCallback = nullptr;
    std::function<void(bool)> _weaponCallback = nullptr;
    std::function<void(bool, uint8_t)> _robotTestCallback = nullptr;
    std::function<void(const TrechoRota *, size_t)> _routeCallback = nullptr;
    const char *const *_testNames = nullptr;
    size_t _numTests = 0;
    std::function<uint8_t()> _motorPolarityCallback = nullptr;

    String _testReadoutJson = "{}";
    String _testResultJson = "{}";
    AutoStrategy _currentAutoStrategy;
    MotionStep _macroTestSteps[8];
};
