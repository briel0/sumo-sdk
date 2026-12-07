#include "AutoMode.hpp"
#include "BleConfigServer.hpp"
#include "CombatStrategy.hpp"
#include "Config.hpp"
#include "RobotTypes.hpp"
#include <Arduino.h>

// Tabela de estratégias agora é carregada diretamente do Config::TABELA_MACROS_ESQ / DIR

// As duas tabelas sao indexadas pelo mesmo id vindo do site: precisam andar juntas.
static_assert(sizeof(Config::TABELA_MACROS_ESQ) == sizeof(Config::TABELA_MACROS_DIR),
              "TABELA_MACROS_ESQ e TABELA_MACROS_DIR precisam ter o mesmo numero de macros!");

// Teto da espera antes da estrategia inicial (o mesmo do campo no site).
static constexpr unsigned long ATRASO_INICIAL_MAX_MS = 5000;

static constexpr int NUM_MACROS = (int)(sizeof(Config::TABELA_MACROS_ESQ) / sizeof(Config::TABELA_MACROS_ESQ[0]));

// Cadencia do painel /sensors. Ver a justificativa no SelectingStrategy.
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

void AutoMode::init() {
    Serial.println("Modo Auto Iniciado.");
    _config = AutoStrategy();

    _strategy.init();

    if(Config::SKIP_SITE_CONFIG) {
        // Sem portal: nunca sobe WiFi, direto pra READY com o AutoStrategy
        // default (macro 0, sem direção, sem arma — a estratégia se vira
        // sozinha com isso, ver MarolaAuto).
        _state = State::Ready;
        Serial.println("[AUTO] Sem configuracao pelo site. Aguardando largada IR (2).");
        return;
    }

    _state = State::SelectingStrategy;

    _configServer.setMacroTestCallback([this](MotionSequence seq) {
        _macroToTest = seq;
        _startMacroTest = true;
    });

    _configServer.setMotorTestCallback([this](bool active) {
        if(!active)
            _testingMotor = false;
        else
            _testingMotor = true;
    });

    _configServer.setSensorTestCallback([this](bool active) {
        if(!active)
            _testingSensor = false;
        else
            _testingSensor = true;
    });

    _configServer.setWeaponCallback([this](bool arm) {
        _weaponCommandArm = arm;
        _weaponCommandPending = true;
    });

    // this é seguro de capturar: o AutoMode e o _drive são globais (ver
    // main.cpp), então nunca saem de escopo.
    _configServer.setMotorPolarityCallback([this]() {
        uint8_t idx = _drive.cyclePolarity();
        Serial.printf("[AUTO] Polaridade dos motores -> config #%u\n", idx);
        return idx;
    });

    _configServer.begin();
}

// _config é a struct com as configurações que vem do site :)

// O LED reflete o estado do frame anterior: é pintado antes da FSM andar.
void AutoMode::showStatus(bool irStart, bool irReady) {
    if(_state == State::SelectingStrategy || _state == State::DisconnectingRadio) {
        _statusLed.strategyWave();
    }
    if(_state == State::Ready) {
        if(irReady) {
            _statusLed.blinkDebug(1, 20);
            _statusLed.setAll(CRGB::Red);
        }
        if(!_readyReceived) {
            _statusLed.setAll(CRGB::Orange);
        }
        if(irStart) {
            _statusLed.setAll(CRGB::Black);
        }
    }
}

void AutoMode::run(bool irStart, bool irReady) {
    showStatus(irStart, irReady);
    _weapons.update();

    // Comando de bancada (botão ARMAR/DESARMAR do site): aplica fora da
    // task do Bluedroid que recebeu o WRITE, e independente do _state —
    // é um override manual, não faz parte da máquina de estados do combate.
    if(_weaponCommandPending) {
        _weaponCommandPending = false;
        if(_weaponCommandArm) {
            _weapons.deploy();
        }
        else {
            _weapons.retract();
        }
    }

    switch(_state) {
        case State::SelectingStrategy:
            // O readout do painel e ESPACADO de proposito. getSensorStatusJSON()
            // e caro: monta String no heap e, na Arruela, faz uma leitura I2C do
            // VL53L0X que BLOQUEIA ate sair amostra nova (dezenas de ms, ate 500
            // no timeout). Chamando todo frame, o loop trava nesse I2C e o
            // dnsServer.processNextRequest() logo abaixo deixa de responder as
            // consultas do celular — o SO conclui que o portal caiu, fecha, e
            // reabre no probe seguinte. Era esse o portal "entrando e saindo".
            // A HUD nao precisa de mais que ~7 amostras por segundo.
            if(_testingSensor && millis() - _lastReadoutMs >= INTERVALO_READOUT_MS) {
                _lastReadoutMs = millis();
                _configServer.setTestReadout(_strategy.getSensorStatusJSON());
            }
            _configServer.update();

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
                if(_player.isPlaying())
                    _player.stop();
                _drive.setSpeed(0, 0);
            }

            if(_configServer.consumePayload(_config)) {
                // Entrega o pacote tatico para a estrategia enquanto ainda da tempo:
                // daqui pra frente o radio morre e nao chega mais nada.
                _strategy.configure(_config);
                _shutdownStartMs = millis();
                _state = State::DisconnectingRadio;
                Serial.println("[AUTO] Estratégia recebida. Dando tempo para o rádio responder...");
            }
            break;
        case State::DisconnectingRadio:
            if(millis() - _shutdownStartMs > 500) {
                _configServer.shutdown();
                _state = State::Ready;
                Serial.println("[AUTO] Rádio morto. Aguardando largada IR.");
            }
            break;
        case State::Ready:
            if(irReady) {
                _readyReceived = true;
            }
            if(irStart) {
                _readyReceived = false;

                if(Config::SKIP_SITE_CONFIG) {
                    // Sem macro de abertura vinda do site: a própria estratégia
                    // arma e anda no mesmo frame (ver MarolaAuto::engage()),
                    // então vai direto pro combate em vez de esperar
                    // Opening — senão a arma só abriria depois da
                    // macro de saque terminar.
                    _state = State::Fighting;
                    Serial.println("[AUTO] LARGADA! Indo direto pro combate.");
                    break;
                }

                _state = State::Opening;

                // A arma abre (ou nao) junto com a estrategia inicial, nunca no
                // ready: ate a largada o robo tem que caber nas medidas.
                if(_config.weapon) {
                    _weapons.deploy();
                }

                // O id vem cru de um parametro HTTP: sem isso, um indice invalido
                // vira ponteiro lixo desreferenciado no exato instante da largada.
                const int macroIdx = constrain(_config.macro, 0, NUM_MACROS - 1);
                if(macroIdx != _config.macro) {
                    Serial.printf("[AUTO] AVISO: macro %d fora da tabela (0..%d). Usando %d.\n", _config.macro,
                                  NUM_MACROS - 1, macroIdx);
                }

                // Distância até o adversário, escolhida no site: muda o tempo dos
                // passos marcados com scalesWithDistance. Perfil sem passo marcado
                // usa 100% e a escolha não muda nada.
                int escalaDistancia = 100;
                if(_config.distance == 'P') {
                    escalaDistancia = Config::DISTANCIA_PERTO_PCT;
                }
                else if(_config.distance == 'L') {
                    escalaDistancia = Config::DISTANCIA_LONGE_PCT;
                }

                // Espera parado antes da estrategia inicial, digitada no site. A
                // arma ja abriu ali em cima: ela sempre abre na largada. O site
                // ja limita, mas o valor chega cru pelo BLE.
                const unsigned long atrasoInicialMs = min((unsigned long)_config.startDelayMs, ATRASO_INICIAL_MAX_MS);

                if(_config.direction == 'D') {
                    _player.play(*Config::TABELA_MACROS_DIR[macroIdx], escalaDistancia, atrasoInicialMs);
                }
                else {
                    _player.play(*Config::TABELA_MACROS_ESQ[macroIdx], escalaDistancia, atrasoInicialMs);
                }
                Serial.println("[AUTO] LARGADA! Executando estratégia.");
            }
            break;
        case State::Opening:
            runOpening();
            break;
        case State::Fighting:
            _strategy.engage();
            break;
    }
}

void AutoMode::runOpening() {
    // Futuramente vamos colocar aqui pra interromper a macro caso o sensor de linha enxergue e etc.
    if(_player.isPlaying()) {
        _player.update(_drive);
    }
    else {
        _state = State::Fighting;
        Serial.println("[AUTO] Saque cego finalizado. Iniciando caçada.");
    }
}
