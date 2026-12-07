#include "SmokerAuto.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "WeaponSystem.hpp"

SmokerAuto::SmokerAuto()
    : _sensorEsq(Config::PIN_JS_ESQ), _sensorDir(Config::PIN_JS_DIR), _sensorFrontal(Config::PIN_JS_FRONT),
      _irEsq(Config::IR_ESQ), _irDir(Config::IR_DIR), _irFrontal(Config::IR_FRONT),
      _linhaEsq(Config::PIN_LINHA_ESQ, Config::LINHA_THRESHOLD_ESQ),
      _linhaDir(Config::PIN_LINHA_DIR, Config::LINHA_THRESHOLD_DIR) {}

void SmokerAuto::init() {
    _sensorEsq.init();
    _sensorDir.init();
    _sensorFrontal.init();
    _irEsq.init();
    _irDir.init();
    _irFrontal.init();
    _linhaEsq.init();
    _linhaDir.init();

    _ultimoLado = Direction::Left;
    _player.stop();
}

void SmokerAuto::configure(const AutoStrategy &cfg) {
    // A busca comeca pelo lado OPOSTO ao da estrategia inicial escolhida no
    // site: quem sai pra direita termina com o adversario a esquerda, e
    // vice-versa. Sem lado escolhido ('X') o saque toca a esquerda, entao a
    // busca comeca pela direita.
    _ultimoLado = cfg.direction == 'D' ? Direction::Left : Direction::Right;

    // Id desconhecido cai na PADRAO pelo default — nunca deixa o robô sem busca.
    switch(cfg.search) {
        case BUSCA_IR:
            _buscaIr = true;
            _pinball = false;
            digitalWrite(Config::PIN_SENSOR_POWER, LOW);
            Serial.println("[SMOKER] Busca IR.");
            break;
        case BUSCA_PINBALL:
            _buscaIr = false;
            _pinball = true;
            digitalWrite(Config::PIN_SENSOR_POWER, HIGH);
            Serial.println("[SMOKER] Busca PINBALL.");
            break;
        case BUSCA_PADRAO:
        default:
            _buscaIr = false;
            _pinball = false;
            digitalWrite(Config::PIN_SENSOR_POWER, HIGH);
            Serial.println("[SMOKER] Busca PADRAO.");
            break;
    }
}

void SmokerAuto::autoEngage(Drive &motores, WeaponSystem &armas) {

    armas.update();

    // Prioridade maxima absoluta: LINHA BRANCA. Vem antes de qualquer busca —
    // nao adianta ganhar o alvo e perder o dojo.
    bool leuEsq = _linhaEsq.hasWhiteLine();
    bool leuDir = _linhaDir.hasWhiteLine();

    if(leuEsq || leuDir) {
        // Reinicia o movimento sempre que ve a linha: fica preso no primeiro
        // passo (re) ate a linha sumir.
        if(leuEsq) {
            _player.play(Config::MACRO_FUGA_LINHA_ESQUERDA);
        }
        else if(leuDir) {
            _player.play(Config::MACRO_FUGA_LINHA_DIREITA);
        }
    }

    // Com a fuga tocando, ela e dona dos motores: nem busca nem ataque opinam.
    if(_player.isPlaying()) {
        _player.update(motores);
        return;
    }

    bool viuEsq = _sensorEsq.hasTarget();
    bool viuDir = _sensorDir.hasTarget();
    bool viuFrente = _sensorFrontal.hasTarget();

    bool irEsq = _irEsq.hasSignal();
    bool irDir = _irDir.hasSignal();
    bool irFrente = _irFrontal.hasSignal();

    // BUSCA IR: os JS40F estão sem alimentação, então quem enxerga são os IRs.
    if(_buscaIr) {
        viuEsq = irEsq;
        viuDir = irDir;
        viuFrente = irFrente;
    }

    if(viuEsq)
        _ultimoLado = Direction::Left;
    else if(viuDir)
        _ultimoLado = Direction::Right;

    // Frontal manda: alvo na frente ataca reto, sem girar.
    // TESTE: a PINBALL esta sem ataque — tirar o !_pinball pra religar.
    if(viuFrente && !_pinball) {
        _ataque(motores);
        return;
    }

    if(_pinball) {
        _buscaPinball(motores, viuEsq, viuDir);
        return;
    }

    _busca(motores, viuEsq, viuDir);
}

void SmokerAuto::_busca(Drive &motores, bool viuEsq, bool viuDir) {
    if(viuEsq) {
        motores.setSpeed(-VEL_BUSCA_GIRO, VEL_BUSCA_GIRO);
        return;
    }
    if(viuDir) {
        motores.setSpeed(VEL_BUSCA_GIRO, -VEL_BUSCA_GIRO);
        return;
    }


    if(_ultimoLado == Direction::Right) {
        motores.setSpeed(45, -45);
    }
    else {
        motores.setSpeed(-45, 45);
    }
}

// Copia da _busca() — ponto de partida da PINBALL, ainda sem comportamento proprio.
void SmokerAuto::_buscaPinball(Drive &motores, bool viuEsq, bool viuDir) {
    if(viuEsq) {
        motores.setSpeed(-VEL_BUSCA_GIRO, VEL_BUSCA_GIRO);
        return;
    }
    if(viuDir) {
        motores.setSpeed(VEL_BUSCA_GIRO, -VEL_BUSCA_GIRO);
        return;
    }

    motores.setSpeed(37, 37);
}

void SmokerAuto::_ataque(Drive &motores) {
    motores.setSpeed(VEL_ATAQUE_MAX, VEL_ATAQUE_MAX);
}

String SmokerAuto::getSensorStatusJSON() {
    String json = "{";
    json += "\"Frontal (JS40F)\": " + String(_sensorFrontal.hasTarget() ? 1 : 0) + ", ";
    json += "\"Esquerda (JS40F)\": " + String(_sensorEsq.hasTarget() ? 1 : 0) + ", ";
    json += "\"Direita (JS40F)\": " + String(_sensorDir.hasTarget() ? 1 : 0) + ", ";
    json += "\"IR Frontal (TSSP4038)\": " + String(_irFrontal.hasSignal() ? 1 : 0) + ", ";
    json += "\"IR Esquerda (TSSP4038)\": " + String(_irEsq.hasSignal() ? 1 : 0) + ", ";
    json += "\"IR Direita (TSSP4038)\": " + String(_irDir.hasSignal() ? 1 : 0) + ", ";
    json += "\"Linha Esq\": " + String(_linhaEsq.readRaw()) + ", ";
    json += "\"Linha Dir\": " + String(_linhaDir.readRaw());
    json += "}";
    return json;
}
