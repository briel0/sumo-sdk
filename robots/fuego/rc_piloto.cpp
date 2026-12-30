#include "rc_piloto.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include <Wire.h>
#include <math.h>

FuegoPiloto::FuegoPiloto() : _imu(Config::IMU_ACCEL_ADDR, Config::IMU_GYRO_ADDR) {}

void FuegoPiloto::init() {
    Wire.begin(Config::PIN_IMU_SDA, Config::PIN_IMU_SCL);
    Wire.setClock(400000);
    _ok = _imu.initGyro();
    if(!_ok) {
        Serial.println("[PILOTO] AVISO: giroscopio nao subiu. Pilotagem sem assistencia.");
        return;
    }
    _imu.filtrarGyro();
    delay(50);
    calibrarZero();
    _leituraUs = _comandoUs = micros();
}

float FuegoPiloto::lerZ() {
    _imu.readGyro();
    float z = _imu.gyroZ_dps();
    return Config::IMU_INVERTIDO ? -z : z;
}

void FuegoPiloto::calibrarZero() {
    for(int tentativa = 1; tentativa <= CALIBRACAO_TENTATIVAS; tentativa++) {
        Serial.println("[PILOTO] Calibrando o zero do giroscopio: robo PARADO por 2 s...");
        double soma = 0;
        double soma2 = 0;
        uint32_t n = 0;
        const uint32_t inicio = micros();
        uint32_t proxima = inicio;
        while(micros() - inicio < CALIBRACAO_MS * 1000UL) {
            if((int32_t)(micros() - proxima) < 0) {
                continue;
            }
            proxima += PERIODO_GIRO_US;
            const double z = lerZ();
            soma += z;
            soma2 += z * z;
            n++;
        }
        _zeroZ = n ? soma / n : 0;
        const double var = n ? soma2 / n - _zeroZ * _zeroZ : 0;
        const double desvio = var > 0 ? sqrt(var) : 0;
        Serial.printf("[PILOTO] Zero do Z: %+.3f dps (desvio %.3f)\n", _zeroZ, desvio);
        if(desvio <= DESVIO_MAX_DPS) {
            return;
        }
        Serial.println("[PILOTO] AVISO: o robo mexeu durante a calibracao.");
    }
}

void FuegoPiloto::atualizar() {
    const uint32_t agora = micros();
    if(!_ok || agora - _leituraUs < PERIODO_GIRO_US) {
        return;
    }
    const float z = lerZ();
    _velDps = z - _zeroZ;
    _angulo += _velDps * ((agora - _leituraUs) * 1e-6);
    _leituraUs = agora;
}

void FuegoPiloto::soltar() {
    _modo = Modo::Solto;
    _saidaEsq = _saidaDir = 0;
}

static double rampa(double atual, int alvo, double passo) {
    // Inverter passa pelo zero.
    if(atual * alvo < 0) {
        atual = 0;
    }
    if(abs(alvo) <= fabs(atual)) {
        return alvo;
    }
    return alvo > 0 ? min(atual + passo, (double)alvo) : max(atual - passo, (double)alvo);
}

void FuegoPiloto::aplicar(Drive &drive, int esq, int dir) {
    const double passo = RAMPA_PCT_POR_S * _dt;
    _saidaEsq = rampa(_saidaEsq, esq, passo);
    _saidaDir = rampa(_saidaDir, dir, passo);
    // setSpeed(0, 0) freia e, ao contrário do brake(), atualiza a última
    // velocidade do Drive.
    drive.setSpeed((int)lround(_saidaEsq), (int)lround(_saidaDir));
}

void FuegoPiloto::dirigir(Drive &drive, int velocidade, int stick) {
    const uint32_t agora = micros();
    // Um loop travado (flash do LED de polaridade) não vira um salto no rumo.
    _dt = min((agora - _comandoUs) * 1e-6, 0.02);
    _comandoUs = agora;

    const Modo modo = velocidade != 0 ? Modo::Andando : stick != 0 ? Modo::GiroParado : Modo::Solto;
    if(modo != _modo) {
        _modo = modo;
        _alvo = _angulo;
        _travando = false;
    }

    switch(_modo) {
        case Modo::Solto:
            aplicar(drive, 0, 0);
            return;
        case Modo::GiroParado:
            girarParado(drive, stick);
            break;
        case Modo::Andando:
            andar(drive, velocidade, stick);
            break;
    }

    if(millis() - _logMs >= LOG_MS) {
        _logMs = millis();
        Serial.printf("[PILOTO] vel %d stick %d | giro %+.0f dps, falta %+.1f graus | motores %.0f %.0f\n", velocidade,
                      stick, _velDps, _alvo - _angulo, _saidaEsq, _saidaDir);
    }
}

double FuegoPiloto::avancarAlvo(double dps) {
    _alvo = constrain(_alvo + dps * _dt, _angulo - ERRO_MAX_GRAUS, _angulo + ERRO_MAX_GRAUS);
    return _alvo - _angulo;
}

void FuegoPiloto::girarParado(Drive &drive, int stick) {
    // Stick pra direita = horário = negativo.
    // O menor empurrão já pede a mínima: abaixo do que o motor consegue girar
    // o robô andaria aos trancos.
    const double sentido = stick > 0 ? -1 : 1;
    const int faixa = max(0, Config::RC_GIRO_MAX_DPS - Config::RC_GIRO_MIN_DPS);
    const double pedido = sentido * (Config::RC_GIRO_MIN_DPS + abs(stick) * faixa / 100.0);
    // O controle do Teste Giro, com o alvo andando na velocidade pedida: o Kd
    // age sobre a diferença de velocidade e a mínima vence o atrito.
    const double saida = sentido * Config::GIRO_VEL_MIN + avancarAlvo(pedido) * Config::GIRO_KP / 10.0 +
                         (pedido - _velDps) * Config::GIRO_KD / 1000.0;
    // Nunca inverte contra o stick: girando rápido demais, só corta (freia).
    const int vel = constrain((int)lround(saida * sentido), 0, Config::GIRO_VEL_MAX.valor());
    const int ccw = (int)sentido * vel;
    aplicar(drive, -ccw, ccw);
}

void FuegoPiloto::andar(Drive &drive, int velocidade, int stick) {
    const double pedido = -stick * Config::RC_CURVA_MAX_DPS / 100.0;

    // Positivo = empurra no anti-horário.
    double correcao;
    if(stick != 0) {
        _travando = true;
        _soltouMs = millis();
        correcao = avancarAlvo(pedido) * Config::ANDAR_KP_RUMO / 10.0 + (pedido - _velDps) * Config::GIRO_KD / 1000.0;
    }
    else if(_travando) {
        _alvo = _angulo;
        correcao = -_velDps * Config::GIRO_KD / 1000.0;
        _travando = fabs(_velDps) > TRAVA_DPS && millis() - _soltouMs < TRAVA_MAX_MS;
    }
    else {
        // O Kd amortece: sem ele a reta passa do rumo, volta e treme.
        correcao = avancarAlvo(0) * Config::ANDAR_KP_RUMO / 10.0 - _velDps * Config::GIRO_KD / 1000.0;
    }

    // A correção não passa do que o gatilho pede: pouco gatilho nunca vira uma
    // roda no talo.
    const double teto = abs(velocidade);
    correcao = constrain(correcao, -teto, teto);

    int esq = velocidade - (int)lround(correcao);
    int dir = velocidade + (int)lround(correcao);
    // Passou de 100%: o excesso sai das duas, pra não perder a diferença.
    const int excesso = max(abs(esq), abs(dir)) - 100;
    if(excesso > 0) {
        const int tira = velocidade > 0 ? excesso : -excesso;
        esq -= tira;
        dir -= tira;
    }
    // Andando, nenhuma roda inverte: a de dentro no máximo para.
    if(velocidade > 0) {
        aplicar(drive, max(esq, 0), max(dir, 0));
    }
    else {
        aplicar(drive, min(esq, 0), min(dir, 0));
    }
}
