#include "auto.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "WeaponSystem.hpp"
#include <Arduino.h>

ArruelaAuto::ArruelaAuto(Drive &drive, WeaponSystem &weapons) : CombatStrategy(drive, weapons), _sensorEsq(Config::PIN_JS_ESQ), _sensorDir(Config::PIN_JS_DIR),
      _sensorFrontal(Config::PIN_JS_FRONT), _sensorDistancia(),
      _linhaEsq(Config::PIN_LINHA_ESQ, Config::LINHA_THRESHOLD_ESQ.referencia()),
      _linhaDir(Config::PIN_LINHA_DIR, Config::LINHA_THRESHOLD_DIR.referencia()) {}

void ArruelaAuto::init() {
    _sensorEsq.init();
    _sensorDir.init();
    _sensorFrontal.init();
    _linhaEsq.init();
    _linhaDir.init();

    // O retorno importa: sem ele a falha do VL53L0X e silenciosa e a BUSCA_TOF
    // gira a luta inteira sem nunca atacar. O configure() consulta este flag.
    _toFOk = _sensorDistancia.init();
    if(!_toFOk) {
        Serial.println("[ARRUELA] AVISO: VL53L0X nao subiu. Buscas por distancia lutam como a PADRAO.");
    }

    _ultimoLado = Direction::Left;
    _ultimaLeituraToF = 0;
    _distanciaMm = ToFSensor::INVALID_READING_MM;
    _inicioGatoPreto = 0;
    _player.stop();
}

void ArruelaAuto::configure(const AutoStrategy &cfg) {
    // A busca comeca pelo lado OPOSTO ao da estrategia inicial escolhida no
    // site: quem sai pra direita termina com o adversario a esquerda, e
    // vice-versa. Sem lado escolhido (Lado::Nenhum) o saque toca a esquerda, entao a
    // busca comeca pela direita.
    _ultimoLado = cfg.lado == Lado::Direita ? Direction::Left : Direction::Right;

    _buscaAtual = escolherBusca(BUSCAS, cfg.busca).fn;

    // Zera o estado do ToF e do gato preto pra uma busca nova nao herdar
    // leitura/contagem da anterior.
    _ultimaLeituraToF = 0;
    _distanciaMm = ToFSensor::INVALID_READING_MM;
    _inicioGatoPreto = 0;
    _batidasLinha = 0;
}

void ArruelaAuto::engage() {
    // 1. Prioridade maxima absoluta: LINHA BRANCA. Vem antes de qualquer busca —
    // nao adianta ganhar o alvo e perder o dojo.
    bool leuEsq = _linhaEsq.hasWhiteLine();
    bool leuDir = _linhaDir.hasWhiteLine();

    if(leuEsq || leuDir) {
        // Batida nova na linha so conta quando nao ha fuga em andamento: os
        // reinicios abaixo, com a linha ainda a vista, sao a mesma batida.
        if(!_player.isPlaying() && _batidasLinha < BATIDAS_PINBALL_ASA) {
            _batidasLinha++;
        }

        // Reinicia o movimento sempre que ve a linha: fica preso no primeiro
        // passo (re) ate a linha sumir.
        if(leuEsq) {
            _player.play(Config::MACRO_FUGA_LINHA_ESQUERDA);
        }
        else if(leuDir) {
            _player.play(Config::MACRO_FUGA_LINHA_DIREITA);
        }
    }

    // 2. Com a fuga tocando, ela e dona dos motores: nem busca nem ataque opinam.
    if(_player.isPlaying()) {
        _player.update(_drive);
        return;
    }

    // 3. Retrato unico do ciclo — todas as buscas decidem em cima dele.
    Leitura l;
    l.esq = _sensorEsq.hasTarget();
    l.dir = _sensorDir.hasTarget();
    l.frente = _sensorFrontal.hasTarget();

    // Leitura espacada do ToF. readRaw() espera no I2C ate sair amostra nova,
    // entao ler todo ciclo prenderia o loop na cadencia do sensor. Sem sensor
    // (ou numa busca que nao usa) nem tenta: cada leitura esperaria o timeout.
    if(_toFOk && buscaUsaToF()) {
        unsigned long agora = millis();
        if(agora - _ultimaLeituraToF >= INTERVALO_TOF_MS) {
            _ultimaLeituraToF = agora;
            _distanciaMm = _sensorDistancia.readRaw();
        }
    }
    else {
        _distanciaMm = ToFSensor::INVALID_READING_MM;
    }
    l.distMm = _distanciaMm;

    if(l.esq) {
        _ultimoLado = Direction::Left;
    }
    else if(l.dir) {
        _ultimoLado = Direction::Right;
    }

    // Quem decide atacar e o modo de busca, nao o engage: cada busca recebe o
    // retrato completo e define seu proprio gatilho de ataque.
    (this->*_buscaAtual)(l);
}

bool ArruelaAuto::buscaUsaToF() const {
    return _buscaAtual == &ArruelaAuto::buscaToF || _buscaAtual == &ArruelaAuto::buscaBalaTensa ||
           _buscaAtual == &ArruelaAuto::buscaGatoPreto;
}

void ArruelaAuto::girarProcurando(const Leitura &l, int vel) {
    if(l.esq) {
        _drive.spin(Direction::Left, vel);
        return;
    }
    if(l.dir) {
        _drive.spin(Direction::Right, vel);
        return;
    }
    _drive.spin(_ultimoLado, vel);
}

void ArruelaAuto::buscaPadrao(const Leitura &l) {
    if(l.frente) {
        ataque(l);
        return;
    }
    girarProcurando(l, VEL_BUSCA_GIRO);
}

// Igual a PINBALL do Smoker: em vez de girar parado quando nao ve ninguem,
// anda reto devagar ate a fuga de borda (la no engage) rebater pra dentro.
void ArruelaAuto::buscaPinball(const Leitura &l) {
    if(l.frente) {
        ataque(l);
        return;
    }
    if(l.esq || l.dir) {
        girarProcurando(l, VEL_BUSCA_GIRO);
        return;
    }
    _drive.setSpeed(VEL_PINBALL, VEL_PINBALL);
}

// PINBALL que comeca cega: ate a terceira batida na linha so anda reto e
// deixa a fuga de borda rebater. Depois disso e a PINBALL normal.
void ArruelaAuto::buscaPinballAsa(const Leitura &l) {
    if(_batidasLinha < BATIDAS_PINBALL_ASA) {
        _drive.setSpeed(VEL_PINBALL, VEL_PINBALL);
        return;
    }

    buscaPinball(l);
}

void ArruelaAuto::buscaLenta(const Leitura &l) {
    if(l.frente) {
        ataque(l);
        return;
    }
    girarProcurando(l, VEL_BUSCA_LENTA);
}

void ArruelaAuto::buscaToF(const Leitura &l) {
    // Sem ToF esse modo nunca atacaria. Melhor lutar com a busca padrao do que
    // girar a luta inteira sem partir pra cima.
    if(!_toFOk) {
        buscaPadrao(l);
        return;
    }

    if(l.distMm < LIMIAR_TOF_MM) {
        // O ToF olha pra frente, entao alvo no alcance e alvo na cara: vai pra
        // cima. O JS40F frontal e ignorado de proposito nesta busca.
        Leitura alvo = l;
        alvo.frente = true;
        ataque(alvo);
        return;
    }

    // Fora do alcance: gira devagar procurando. Devagar de proposito — o cone do
    // VL53L0X e estreito e so e amostrado a cada INTERVALO_TOF_MS, entao girando
    // rapido o alvo atravessa o cone entre duas leituras e o gatilho nunca arma.
    // Os laterais seguem orientando o giro: eles trazem o oponente pro arco
    // frontal e o ToF confirma a distancia.
    girarProcurando(l, VEL_BUSCA_LENTA);
}

void ArruelaAuto::buscaBalaTensa(const Leitura &l) {
    // Sem ToF esse modo nunca dispararia a curvinha. Melhor lutar com a busca
    // padrao do que girar a luta inteira sem reagir.
    if(!_toFOk) {
        buscaPadrao(l);
        return;
    }

    if(l.distMm < LIMIAR_TOF_MM) {
        // Em vez de partir reto pra cima, dispara uma curvinha pro ultimo
        // lado conhecido. engage() confere _player.isPlaying() antes de
        // chamar a busca de novo, entao a partir daqui quem dirige os
        // motores e' o MotionPlayer ate a macro terminar.
        const MotionSequence &curvinha =
            _ultimoLado == Direction::Right ? Config::MACRO_CURVINHA_DIREITA : Config::MACRO_CURVINHA_ESQUERDA;
        _player.play(curvinha);
        Serial.println("[ARRUELA] BALA TENSA: VL confirmou alvo perto. Disparando curvinha.");
        return;
    }

    // Fora do alcance: mesma varredura das outras buscas.
    girarProcurando(l, VEL_BUSCA_LENTA);
}

// Sem ToF (distMm fica invalido) so alinha e cai pra PADRAO no fim da janela.
void ArruelaAuto::buscaGatoPreto(const Leitura &l) {
    if(_inicioGatoPreto == 0) {
        _inicioGatoPreto = millis();
    }

    bool confirmou = l.distMm < LIMIAR_GATO_PRETO_MM;
    bool esgotou = millis() - _inicioGatoPreto >= DURACAO_GATO_PRETO_MS;
    if(confirmou || esgotou) {
        _buscaAtual = &ArruelaAuto::buscaPadrao;
        buscaPadrao(l);
        return;
    }

    girarProcurando(l, VEL_BUSCA_LENTA);
}

void ArruelaAuto::ataque(const Leitura &l) {
    if(!l.frente && !l.esq && !l.dir) {
        _drive.setSpeed(0, 0);
        return;
    }
    if(l.frente) {
        _drive.setSpeed(VEL_ATAQUE_MAX, VEL_ATAQUE_MAX);
        return;
    }
    if(l.esq && !l.dir) {
        _drive.setSpeed(VEL_ATAQUE_REDUZIDA, VEL_ATAQUE_MAX);
        return;
    }
    if(l.dir && !l.esq) {
        _drive.setSpeed(VEL_ATAQUE_MAX, VEL_ATAQUE_REDUZIDA);
        return;
    }
    _drive.setSpeed(VEL_ATAQUE_MAX, VEL_ATAQUE_MAX);
}

String ArruelaAuto::getSensorStatusJSON() {
    String json = "{";
    json += "\"Frontal (JS40F)\": " + String(_sensorFrontal.hasTarget() ? 1 : 0) + ", ";
    json += "\"Esquerda (JS40F)\": " + String(_sensorEsq.hasTarget() ? 1 : 0) + ", ";
    json += "\"Direita (JS40F)\": " + String(_sensorDir.hasTarget() ? 1 : 0) + ", ";
    json += "\"Distancia (ToF)\": " + String(_sensorDistancia.readRaw()) + ", ";
    json += "\"Linha Esq\": " + String(_linhaEsq.readRaw()) + ", ";
    json += "\"Linha Dir\": " + String(_linhaDir.readRaw());
    json += "}";
    return json;
}