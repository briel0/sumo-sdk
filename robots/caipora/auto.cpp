#include "auto.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "WeaponSystem.hpp"

CaiporaAuto::CaiporaAuto(Drive &drive, WeaponSystem &weapons)
    : CombatStrategy(drive, weapons), _ldr(PIN_LDR), _vlFrenteEsq(PIN_XSHUT_FRENTE_ESQ, 0x30),
      _vlLateralEsq(PIN_XSHUT_LATERAL_ESQ, 0x31), _vlFrenteDir(PIN_XSHUT_FRENTE_DIR, 0x32),
      _vlLateralDir(PIN_XSHUT_LATERAL_DIR, 0x33) {}

void CaiporaAuto::init() {
    _ldr.init();

    _vlFrenteEsq.disable();
    _vlLateralEsq.disable();
    _vlFrenteDir.disable();
    _vlLateralDir.disable();
    delay(20);

    _frenteEsqOk = _vlFrenteEsq.init();
    _lateralEsqOk = _vlLateralEsq.init();
    _frenteDirOk = _vlFrenteDir.init();
    _lateralDirOk = _vlLateralDir.init();

    if(!_frenteEsqOk)
        Serial.println("[CAIPORA] AVISO: VL53L0X Frente Esq nao subiu.");
    if(!_lateralEsqOk)
        Serial.println("[CAIPORA] AVISO: VL53L0X Lateral Esq nao subiu. Busca vai ignorar esse lado.");
    if(!_frenteDirOk)
        Serial.println("[CAIPORA] AVISO: VL53L0X Frente Dir nao subiu.");
    if(!_lateralDirOk)
        Serial.println("[CAIPORA] AVISO: VL53L0X Lateral Dir nao subiu. Busca vai ignorar esse lado.");

    _ultimoLado = Direction::Left;
    _player.stop();
}

void CaiporaAuto::configure(const AutoStrategy &cfg) {
    // A busca comeca pelo lado OPOSTO ao da estrategia inicial escolhida no
    // site: quem sai pra direita termina com o adversario a esquerda, e
    // vice-versa. Sem lado escolhido ('X') o saque toca a esquerda, entao a
    // busca comeca pela direita.
    _ultimoLado = cfg.lado == Lado::Direita ? Direction::Left : Direction::Right;

    _buscaAtual = escolherBusca(BUSCAS, cfg.busca).fn;
}

void CaiporaAuto::engage() {

    // 1. Se o MotionPlayer estiver tocando alguma macro (ex: largada), ele assume o controle
    if(_player.isPlaying()) {
        _player.update(_drive);
        return;
    }

    unsigned long agora = millis();
    if(agora - _ultimaLeituraToF >= INTERVALO_TOF_MS) {
        _ultimaLeituraToF = agora;
        _leituraFrenteEsq = _frenteEsqOk ? _vlFrenteEsq.readRaw() : SEM_LEITURA_MM;
        _leituraLateralEsq = _lateralEsqOk ? _vlLateralEsq.readRaw() : SEM_LEITURA_MM;
        _leituraFrenteDir = _frenteDirOk ? _vlFrenteDir.readRaw() : SEM_LEITURA_MM;
        _leituraLateralDir = _lateralDirOk ? _vlLateralDir.readRaw() : SEM_LEITURA_MM;
    }

    LeituraCaipora l;
    l.frenteEsq = _leituraFrenteEsq;
    l.lateralEsq = _leituraLateralEsq;
    l.frenteDir = _leituraFrenteDir;
    l.lateralDir = _leituraLateralDir;
    // LDR faz o papel do JS40F frontal do Arruela: abaixo do limiar, algo
    // bloqueou a luz de cima — alvo na cara.
    l.ldr = _ldr.readRaw();

    (this->*_buscaAtual)(l);
}

void CaiporaAuto::buscaRapidaDefensiva(const LeituraCaipora &l) {
    buscaRapida(l, 0);
}

void CaiporaAuto::buscaLentaDefensiva(const LeituraCaipora &l) {
    buscaLenta(l, 0);
}

void CaiporaAuto::buscaRapidaOfensiva(const LeituraCaipora &l) {
    buscaRapida(l, VEL_OFENSIVA);
}

void CaiporaAuto::buscaLentaOfensiva(const LeituraCaipora &l) {
    buscaLenta(l, VEL_OFENSIVA);
}

void CaiporaAuto::buscaRapida(const LeituraCaipora &l, int velSemAlvo) {

    if(l.ldr < LIMIAR_LDR) {
        _drive.setSpeed(VEL_ATAQUE, VEL_ATAQUE);
        return;
    }

    if(l.frenteEsq <= 500 && l.frenteDir <= 500) {
        _drive.setSpeed(50, 50);
        return;
    }

    if(l.frenteEsq <= 500) {
        _drive.spin(Direction::Left, 55);
        _ultimoLado = Direction::Left;
        return;
    }

    if(l.frenteDir <= 500) {
        _drive.spin(Direction::Right, 55);
        _ultimoLado = Direction::Right;
        return;
    }

    _drive.spin(_ultimoLado, 50);

    _drive.setSpeed(velSemAlvo, velSemAlvo);
}

void CaiporaAuto::buscaLenta(const LeituraCaipora &l, int velSemAlvo) {

    if(l.ldr < LIMIAR_LDR) {
        _drive.setSpeed(VEL_ATAQUE, VEL_ATAQUE);
        return;
    }

    if(l.frenteEsq <= 500 && l.frenteDir <= 500) {
        _drive.setSpeed(35, 35);
        return;
    }

    if(l.frenteEsq <= 500) {
        _drive.spin(Direction::Left, 55);
        _ultimoLado = Direction::Left;
        return;
    }

    if(l.frenteDir <= 500) {
        _drive.spin(Direction::Right, 55);
        _ultimoLado = Direction::Right;
        return;
    }

    _drive.spin(_ultimoLado, 50);

    _drive.setSpeed(velSemAlvo, velSemAlvo);
}

String CaiporaAuto::getSensorStatusJSON() {
    // -1 pra sensor que falhou no init(): sem isso o painel de bancada (lido a
    // cada 150ms pelo BenchPanel) ia bater o timeout de 500ms num sensor morto.
    String json = "{";
    json += "\"LDR\": " + String(_ldr.readRaw()) + ", ";
    json += "\"VL Frente Esq (mm)\": " + String(_frenteEsqOk ? (int)_vlFrenteEsq.readRaw() : -1) + ", ";
    json += "\"VL Lat Esq (mm)\": " + String(_lateralEsqOk ? (int)_vlLateralEsq.readRaw() : -1) + ", ";
    json += "\"VL Frente Dir (mm)\": " + String(_frenteDirOk ? (int)_vlFrenteDir.readRaw() : -1) + ", ";
    json += "\"VL Lat Dir (mm)\": " + String(_lateralDirOk ? (int)_vlLateralDir.readRaw() : -1);
    json += "}";
    return json;
}
