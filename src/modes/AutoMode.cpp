#include "AutoMode.hpp"
#include "BleConfigServer.hpp"
#include "CombatStrategy.hpp"
#include "Config.hpp"
#include "RobotTypes.hpp"
#include <Arduino.h>

// As duas tabelas sao indexadas pelo mesmo id vindo do site: precisam andar juntas.
static_assert(sizeof(Config::TABELA_MACROS_ESQ) == sizeof(Config::TABELA_MACROS_DIR),
              "TABELA_MACROS_ESQ e TABELA_MACROS_DIR precisam ter o mesmo numero de macros!");

// Teto da espera antes da estrategia inicial (o mesmo do campo no site).
static constexpr unsigned long ATRASO_INICIAL_MAX_MS = 5000;

static constexpr int NUM_MACROS = (int)(sizeof(Config::TABELA_MACROS_ESQ) / sizeof(Config::TABELA_MACROS_ESQ[0]));

// A macro de abertura, já resolvida a partir do pacote do site.
struct Opening {
    const MotionSequence *macro;
    int distancePercent;
    unsigned long startDelayMs;
};

// Os valores chegam crus pelo BLE: o site já limita, mas aqui é a última
// barreira antes da largada.
static Opening buildOpening(const AutoStrategy &config) {
    // Sem isso, um índice inválido vira ponteiro lixo desreferenciado no
    // exato instante da largada.
    const int macroIdx = constrain(config.macro, 0, NUM_MACROS - 1);
    if(macroIdx != config.macro) {
        Serial.printf("[AUTO] AVISO: macro %d fora da tabela (0..%d). Usando %d.\n", config.macro, NUM_MACROS - 1,
                      macroIdx);
    }

    // Distância até o adversário, escolhida no site: muda o tempo dos
    // passos marcados com scalesWithDistance. Perfil sem passo marcado
    // usa 100% e a escolha não muda nada.
    int distancePercent = 100;
    if(config.distance == 'P') {
        distancePercent = Config::DISTANCIA_PERTO_PCT;
    }
    else if(config.distance == 'L') {
        distancePercent = Config::DISTANCIA_LONGE_PCT;
    }

    // Espera parado antes da macro, digitada no site.
    const unsigned long startDelayMs = min((unsigned long)config.startDelayMs, ATRASO_INICIAL_MAX_MS);

    const MotionSequence *macro =
        config.direction == 'D' ? Config::TABELA_MACROS_DIR[macroIdx] : Config::TABELA_MACROS_ESQ[macroIdx];
    return {macro, distancePercent, startDelayMs};
}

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

    _bench.begin();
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

    _bench.applyWeaponCommand();

    switch(_state) {
        case State::SelectingStrategy:
            _bench.publishSensorReadout();
            _configServer.update();
            _bench.runMotionTests();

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

                const Opening opening = buildOpening(_config);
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
