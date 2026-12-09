#include "auto.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "WeaponSystem.hpp"

MarolaAuto::MarolaAuto(Drive &drive, WeaponSystem &weapons)
    : CombatStrategy(drive, weapons), _ldrEsq(Config::PIN_LDR_ESQ), _ldrDir(Config::PIN_LDR_DIR),
      _ldrFrente(Config::PIN_LDR_FRONT), _linhaEsq(Config::PIN_LINHA_ESQ, Config::LINHA_THRESHOLD_ESQ.referencia()),
      _linhaDir(Config::PIN_LINHA_DIR, Config::LINHA_THRESHOLD_DIR.referencia()) {}

void MarolaAuto::init() {
    _ldrEsq.init();
    _ldrDir.init();
    _ldrFrente.init();
    _linhaEsq.init();
    _linhaDir.init();

    _tempoEntradaCombate = 0;
    _player.stop();
}

void MarolaAuto::configure(const AutoStrategy &cfg) {
    _giroInicialMacro = nullptr;
    _velAvanco = VEL_ATAQUE_MAX;
    _frentaoAposTempo = false;

    switch(cfg.busca) {
        case BUSCA_LINHA_FRENTAO:
            _atrasoAbrirAsaMs = 100;
            _bloqueiaAteAbrir = false;
            _velAvanco = VEL_BUSCA_LINHA;
            _frentaoAposTempo = true;
            Serial.printf("[MAROLA] Busca SENSOR DE LINHA + FRENTAO (avanca a %d%%, no talo apos %dms).\n",
                          VEL_BUSCA_LINHA.valor(), FRENTAO_APOS_MS.valor());
            break;
        case BUSCA_LINHA:
            _atrasoAbrirAsaMs = 100;
            _bloqueiaAteAbrir = false;
            _velAvanco = VEL_BUSCA_LINHA;
            Serial.printf("[MAROLA] Busca SENSOR DE LINHA (avanca a %d%%).\n", VEL_BUSCA_LINHA.valor());
            break;
        case ASA_DELAY_500:
            _atrasoAbrirAsaMs = 500;
            _bloqueiaAteAbrir = true;
            Serial.println("[MAROLA] Asa abre durante os 500ms (parado até o fim da espera).");
            break;
        case ASA_DELAY_100_GIRO:
            _atrasoAbrirAsaMs = 100;
            _bloqueiaAteAbrir = false;
            _giroInicialMacro =
                cfg.lado == Lado::Direita ? &Config::MACRO_GIRO_INICIAL_DIREITA : &Config::MACRO_GIRO_INICIAL_ESQUERDA;
            Serial.printf("[MAROLA] Asa abre durante os 100ms, com giro inicial pra %s antes de avançar.\n",
                          cfg.lado == Lado::Direita ? "direita" : "esquerda");
            break;
        case ASA_DELAY_100:
        default:
            _atrasoAbrirAsaMs = 100;
            _bloqueiaAteAbrir = false;
            Serial.println("[MAROLA] Asa abre durante os 100ms (anda desde o início).");
            break;
    }
}

void MarolaAuto::engage() {
    _weapons.update();

    if(_tempoEntradaCombate == 0) {
        _tempoEntradaCombate = millis();
        if(_giroInicialMacro != nullptr) {
            _player.play(*_giroInicialMacro);
        }
    }

    // A asa abre logo de cara em qualquer modo — inclusive durante o giro
    // inicial — o delay escolhido no site e' só o tempo que ela física leva
    // pra terminar de abrir, não um atraso pra começar a abrir.
    if(!_weapons.isDeployed()) {
        _weapons.deploy();
    }

    // Prioridade maxima sobre os motores: LINHA BRANCA. Vem antes do giro
    // inicial, da espera da asa e do avanco — nao adianta ganhar o alvo e
    // perder o dojo.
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

    // Com a fuga de borda ou o giro inicial (ASA_DELAY_100_GIRO) tocando, o
    // player e' dono dos motores até a macro terminar — só então o fluxo
    // normal abaixo assume.
    if(_player.isPlaying()) {
        _player.update(_drive);
        return;
    }

    unsigned long decorrido = millis() - _tempoEntradaCombate;

    // Só o modo 500ms é bloqueante pro movimento: fica parado até o fim da
    // janela e só então sai andando. 100ms já anda desde o primeiro frame.
    if(_bloqueiaAteAbrir && decorrido < _atrasoAbrirAsaMs) {
        _drive.setSpeed(0, 0);
        return;
    }

    // BUSCA_LINHA_FRENTAO: passado o tempo, larga a velocidade de busca e vai no talo.
    if(_frentaoAposTempo && decorrido >= FRENTAO_APOS_MS) {
        _drive.setSpeed(VEL_ATAQUE_MAX, VEL_ATAQUE_MAX);
        return;
    }

    // Auto simplificado: anda pra frente até o STOP do IR (botão 3, ver main_auto.cpp).
    _drive.setSpeed(_velAvanco, _velAvanco);
}

String MarolaAuto::getSensorStatusJSON() {
    String json = "{";
    json += "\"Linha Esq\": " + String(_linhaEsq.readRaw()) + ", ";
    json += "\"Linha Dir\": " + String(_linhaDir.readRaw()) + ", ";
    json += "\"LDR Esq\": " + String(_ldrEsq.readRaw()) + ", ";
    json += "\"LDR Dir\": " + String(_ldrDir.readRaw()) + ", ";
    json += "\"LDR Front\": " + String(_ldrFrente.readRaw());
    json += "}";
    return json;
}
