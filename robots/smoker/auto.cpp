#include "auto.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "WeaponSystem.hpp"

SmokerAuto::SmokerAuto(Drive &drive, WeaponSystem &weapons)
    : CombatStrategy(drive, weapons), _sensorEsq(Config::PIN_JS_ESQ), _sensorDir(Config::PIN_JS_DIR),
      _sensorFrontal(Config::PIN_JS_FRONT), _irEsq(Config::IR_ESQ), _irDir(Config::IR_DIR),
      _irFrontal(Config::IR_FRONT), _linhaEsq(Config::PIN_LINHA_ESQ, Config::LINHA_THRESHOLD_ESQ.referencia()),
      _linhaDir(Config::PIN_LINHA_DIR, Config::LINHA_THRESHOLD_DIR.referencia()) {}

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
    _ultimoLado = cfg.lado == Lado::Direita ? Direction::Left : Direction::Right;

    _buscaAtual = escolherBusca(BUSCAS, cfg.busca).fn;

    // So a BUSCA IR desliga os JS40F: o IR que eles emitem cegaria os TSSP4038.
    digitalWrite(Config::PIN_SENSOR_POWER, buscaUsaIr() ? LOW : HIGH);
}

void SmokerAuto::engage() {

    _weapons.update();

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
        _player.update(_drive);
        return;
    }

    // BUSCA IR: os JS40F estão sem alimentação, então quem enxerga são os IRs.
    LeituraSmoker l;
    if(buscaUsaIr()) {
        l.esq = _irEsq.hasSignal();
        l.dir = _irDir.hasSignal();
        l.frente = _irFrontal.hasSignal();
    }
    else {
        l.esq = _sensorEsq.hasTarget();
        l.dir = _sensorDir.hasTarget();
        l.frente = _sensorFrontal.hasTarget();
    }

    if(l.esq)
        _ultimoLado = Direction::Left;
    else if(l.dir)
        _ultimoLado = Direction::Right;

    (this->*_buscaAtual)(l);
}

bool SmokerAuto::buscaUsaIr() const {
    return _buscaAtual == &SmokerAuto::buscaIr;
}

void SmokerAuto::buscaPadrao(const LeituraSmoker &l) {
    // Frontal manda: alvo na frente ataca reto, sem girar.
    if(l.frente) {
        ataque();
        return;
    }
    if(l.esq) {
        _drive.spin(Direction::Left, VEL_BUSCA_GIRO);
        return;
    }
    if(l.dir) {
        _drive.spin(Direction::Right, VEL_BUSCA_GIRO);
        return;
    }

    _drive.spin(_ultimoLado, 45);
}

// A diferenca da PADRAO esta no retrato (IR no lugar dos JS40F), montado
// pelo engage(); a decisao e a mesma.
void SmokerAuto::buscaIr(const LeituraSmoker &l) {
    buscaPadrao(l);
}

// Copia da PADRAO — ponto de partida da PINBALL, ainda sem comportamento proprio.
// TESTE: a PINBALL esta sem ataque — religar o "if(l.frente) ataque()" da PADRAO.
void SmokerAuto::buscaPinball(const LeituraSmoker &l) {
    if(l.esq) {
        _drive.spin(Direction::Left, VEL_BUSCA_GIRO);
        return;
    }
    if(l.dir) {
        _drive.spin(Direction::Right, VEL_BUSCA_GIRO);
        return;
    }

    _drive.setSpeed(37, 37);
}

void SmokerAuto::ataque() {
    _drive.setSpeed(VEL_ATAQUE_MAX, VEL_ATAQUE_MAX);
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
