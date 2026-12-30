#include "AutoMode.hpp"
#include "BleConfigServer.hpp"
#include "CombatStrategy.hpp"
#include "Config.hpp"
#include "RobotTypes.hpp"
#include <Arduino.h>

// Teto da espera antes da estrategia inicial (o mesmo do campo no site).
static constexpr unsigned long ATRASO_INICIAL_MAX_MS = 5000;

// O id da abertura que vem do site é a posição dela no ABERTURAS do robô.
static constexpr int NUM_MACROS = (int)(sizeof(Config::ABERTURAS) / sizeof(Config::ABERTURAS[0]));

// A macro de abertura, já resolvida a partir do pacote do site.
struct Opening {
    const MotionSequence *macro;
    int distancePercent;
    unsigned long startDelayMs;
};

// Os valores chegam crus pelo BLE: o site já limita, mas aqui é a última
// barreira antes da largada.
static Opening buildOpening(const AutoStrategy &config, bool aceitaRota) {
    // Sem isso, um índice inválido vira ponteiro lixo desreferenciado no
    // exato instante da largada.
    const bool rota = aceitaRota && config.macro == ABERTURA_ROTA;
    const int macroIdx = rota ? 0 : constrain(config.macro, 0, NUM_MACROS - 1);
    if(!rota && macroIdx != config.macro) {
        Serial.printf("[AUTO] AVISO: macro %d fora da tabela (0..%d). Usando %d.\n", config.macro, NUM_MACROS - 1,
                      macroIdx);
    }

    // Distância até o adversário, escolhida no site: muda o tempo dos
    // passos marcados com scalesWithDistance. Perfil sem passo marcado
    // usa 100% e a escolha não muda nada.
    int distancePercent = 100;
    if(config.distancia == Distancia::Perto) {
        distancePercent = Config::DISTANCIA_PERTO_PCT;
    }
    else if(config.distancia == Distancia::Longe) {
        distancePercent = Config::DISTANCIA_LONGE_PCT;
    }

    // Espera parado antes da macro, digitada no site.
    const unsigned long startDelayMs = min((unsigned long)config.atrasoInicialMs, ATRASO_INICIAL_MAX_MS);

    const Abertura &abertura = Config::ABERTURAS[macroIdx];
    const MotionSequence *macro = config.lado == Lado::Direita ? &abertura.direita : &abertura.esquerda;
    // Com a rota, o player só conta o atraso inicial: a estratégia percorre o
    // desenho já no combate.
    return {rota ? &SEM_MACRO : macro, distancePercent, startDelayMs};
}

void AutoMode::init() {
    Serial.println("Modo Auto Iniciado.");
    _config = AutoStrategy();

    _strategy.init();

    _state = State::SelectingStrategy;

    _bench.begin();
    _configServer.begin();
}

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

    _bench.applyWeaponCommand();

    switch(_state) {
        case State::SelectingStrategy:
            _bench.publishSensorReadout();
            _configServer.update();
            _bench.runMotionTests();

            if(_configServer.consumePayload(_config)) {
                _bench.stopRobotTest();
                // Entrega o pacote tatico para a estrategia enquanto ainda da tempo:
                // daqui pra frente o radio morre e nao chega mais nada.
                _bench.aplicarRota();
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

                _state = State::Opening;

                // A arma abre (ou nao) junto com a estrategia inicial, nunca no
                // ready: ate a largada o robo tem que caber nas medidas.
                if(_config.armar) {
                    _weapons.deploy();
                }

                const Opening opening = buildOpening(_config, _strategy.aceitaRota());
                _player.play(*opening.macro, opening.distancePercent, opening.startDelayMs);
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
