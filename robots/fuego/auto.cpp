#include "auto.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "WeaponSystem.hpp"
#include <Arduino.h>
#include <Wire.h>
#include <math.h>

FuegoAuto::FuegoAuto(Drive &drive, WeaponSystem &weapons) : CombatStrategy(drive, weapons), _imu(Config::IMU_ACCEL_ADDR, Config::IMU_GYRO_ADDR) {}

void FuegoAuto::init() {
    // O main_auto.cpp já subiu o Wire (21/22) a 100 kHz. A leitura do
    // giroscópio só cabe nos 500 µs a 400 kHz, o máximo do BMI088.
    Wire.setClock(400000);

    _imuOk = _imu.initGyro();
    if(!_imuOk) {
        // ID 0x00 = ninguém respondeu nesse endereço: confira o
        // IMU_GYRO_ADDR do robot.hpp contra a varredura do fuego_sensores.
        Serial.printf("[FUEGO] AVISO: giroscopio nao subiu em 0x%02X (ID lido 0x%02X, esperado 0x%02X). O robo nao vai "
                      "girar.\n",
                      Config::IMU_GYRO_ADDR, _imu.gyroChipId(), ImuSensor::GYRO_CHIP_ID);
    }
    _fase = Fase::Esperando;
}

void FuegoAuto::configure(const AutoStrategy &cfg) {
    _buscaAtual = escolherBusca(BUSCAS, cfg.busca).fn;
    _fase = Fase::Esperando;
    if(_imuOk) {
        calibrarZero();
    }
}

float FuegoAuto::lerZBruto() {
    _imu.readGyro();
    float z = _imu.gyroZ_dps();
    return Config::IMU_INVERTIDO ? -z : z;
}

// Bloqueia CALIBRACAO_MS lendo no mesmo ritmo do giro. A média é o desvio do
// zero, descontado de cada leitura durante o giro.
void FuegoAuto::calibrarZero() {
    Serial.println("[FUEGO] Calibrando o zero do giroscopio: robo PARADO por 2 s...");
    double soma = 0;
    double soma2 = 0;
    uint32_t n = 0;
    uint32_t inicio = micros();
    uint32_t proxima = inicio;
    while(micros() - inicio < CALIBRACAO_MS * 1000UL) {
        uint32_t agora = micros();
        if((int32_t)(agora - proxima) < 0) {
            continue;
        }
        proxima += PERIODO_GIRO_US;
        double z = lerZBruto();
        soma += z;
        soma2 += z * z;
        n++;
    }
    _zeroZ = n ? soma / n : 0;
    double var = n ? soma2 / n - _zeroZ * _zeroZ : 0;
    double desvio = var > 0 ? sqrt(var) : 0;
    _desvioZ = desvio;
    Serial.printf("[FUEGO] Zero do Z: %+.3f dps (desvio %.3f, %u amostras)\n", _zeroZ, desvio, n);
    if(desvio > DESVIO_MAX_CALIBRACAO_DPS) {
        Serial.println("[FUEGO] AVISO: desvio alto, o robo mexeu? Mande a configuracao de novo com ele parado.");
    }
}

void FuegoAuto::engage() {
    if(_fase == Fase::Terminado) {
        return;
    }
    if(!_imuOk) {
        Serial.println("[FUEGO] Sem giroscopio: o robo fica parado.");
        terminar();
        return;
    }
    (this->*_buscaAtual)();
}

void FuegoAuto::terminar() {
    _anguloFreada = _anguloGraus;
    _velFreada = _velDps;
    _duracaoMs = millis() - _inicioMs;
    _drive.brake();
    _fase = Fase::Terminado;
}

bool FuegoAuto::avancarLeitura() {
    uint32_t agora = micros();

    // Primeiro engage() depois da largada: a busca começa daqui.
    if(_fase == Fase::Esperando) {
        _fase = Fase::Rodando;
        _anguloGraus = 0;
        _velDps = 0;
        _inicioMs = millis();
        _ultimaLeituraUs = agora;
        _proximaLeituraUs = agora;
        // Só o ANDAR usa; calculado uma vez, com os parâmetros da largada.
        _duracaoAndarMs = ATRASO_ARRANCADA_MS + (unsigned long)DISTANCIA_CM * 10000UL / VEL_MEDIDA_MMS;
    }

    if((int32_t)(agora - _proximaLeituraUs) < 0) {
        return false;
    }
    _proximaLeituraUs += PERIODO_GIRO_US;
    // Atrasou mais de um período: retoma o compasso de agora.
    if((int32_t)(agora - _proximaLeituraUs) >= 0) {
        _proximaLeituraUs = agora + PERIODO_GIRO_US;
    }

    // Usa o tempo de verdade entre as leituras, não os 500 µs nominais.
    _velDps = lerZBruto() - _zeroZ;
    _anguloGraus += _velDps * ((agora - _ultimaLeituraUs) * 1e-6);
    _ultimaLeituraUs = agora;
    return true;
}

void FuegoAuto::buscaGiroAngulo() {
    if(!avancarLeitura()) {
        return;
    }

    double erro = ANGULO_ALVO - _anguloGraus;
    bool chegou = fabs(erro) <= TOLERANCIA;
    _chegou = chegou;
    if(chegou || millis() - _inicioMs >= (unsigned long)TEMPO_MAX_MS.valor()) {
        terminar();
        Serial.printf("[FUEGO] Giro terminado (%s): alvo %d, angulo ao frear %+.1f graus, %lu ms\n",
                      chegou ? "chegou" : "ESTOUROU O TEMPO MAXIMO", ANGULO_ALVO.valor(), _anguloGraus,
                      millis() - _inicioMs);
        return;
    }

    double saida = erro * KP / 10.0 - _velDps * KD / 1000.0;
    int vel = (int)lround(fabs(saida));
    // O piso só vale indo pro alvo: é pra vencer o atrito. Freando (sinal
    // contrário ao do erro), um piso viraria um tranco pra trás.
    if(saida * erro > 0) {
        vel = max(vel, VEL_MIN.valor());
    }
    vel = min(vel, VEL_MAX.valor());
    // Saída positiva = empurra no anti-horário = pra esquerda.
    _drive.spin(saida > 0 ? Direction::Left : Direction::Right, vel);
}

void FuegoAuto::buscaAndarDistancia() {
    if(!avancarLeitura()) {
        return;
    }

    if(millis() - _inicioMs >= _duracaoAndarMs) {
        terminar();
        Serial.printf("[FUEGO] Andar terminado: %d cm pedidos, %lu ms andando, rumo ao frear %+.1f graus\n",
                      DISTANCIA_CM.valor(), _duracaoAndarMs, _anguloGraus);
        return;
    }

    // _anguloGraus positivo = desviou pro anti-horário: a roda esquerda
    // acelera e a direita freia pra voltar ao rumo do começo.
    int correcao = (int)lround(_anguloGraus * KP_RUMO / 10.0);
    int esq = constrain(VEL_ANDAR + correcao, -100, 100);
    int dir = constrain(VEL_ANDAR - correcao, -100, 100);
    _drive.setSpeed(esq, dir);
}

void FuegoAuto::manterRumo() {
    if(!avancarLeitura()) {
        return;
    }

    // O alvo é o ângulo 0, a direção da largada.
    double desvio = fabs(_anguloGraus);
    _erroMax = max(_erroMax, desvio);

    if(desvio <= RUMO_TOLERANCIA) {
        // setSpeed(0, 0) e não brake(): o brake() não atualiza a última
        // velocidade do Drive, e o próximo comando igual seria ignorado.
        _drive.setSpeed(0, 0);
        return;
    }

    int vel = (int)lround(desvio * RUMO_KP / 10.0);
    vel = max(vel, RUMO_VEL_MIN.valor());
    vel = min(vel, RUMO_VEL_MAX.valor());
    // Ângulo positivo = desviou pro anti-horário = volta pra direita.
    _drive.spin(_anguloGraus > 0 ? Direction::Right : Direction::Left, vel);
}

size_t FuegoAuto::numTestes() const {
    return sizeof(TESTES) / sizeof(TESTES[0]);
}

const char *FuegoAuto::nomeTeste(size_t i) const {
    return TESTES[i].nome;
}

void FuegoAuto::iniciarTeste(size_t i) {
    _teste = i;
    _assentando = false;
    _interrompido = false;
    _fase = Fase::Esperando;
    if(_imuOk) {
        calibrarZero();
    }
    // Se o teste for parado antes da primeira leitura, o resultado não pode
    // mostrar os números do anterior.
    _anguloGraus = 0;
    _erroMax = 0;
    _inicioMs = millis();
    // Parado dentro da tolerância, o Teste Rumo ainda não mandou nada ao motor.
    _drive.brake();
}

bool FuegoAuto::rodarTeste() {
    if(!_imuOk) {
        return false;
    }
    if(_fase != Fase::Terminado) {
        (this->*TESTES[_teste].fn)();
        return true;
    }
    if(!_assentando) {
        _assentando = true;
        _freadaMs = millis();
    }
    avancarLeitura();
    return millis() - _freadaMs < ASSENTAR_MS;
}

void FuegoAuto::pararTeste() {
    // Já freado (assentando): a medida vale, não sobrescreve.
    if(_fase != Fase::Terminado) {
        terminar();
        _interrompido = true;
    }
}

static void campo(String &campos, const char *nome, const String &valor) {
    if(campos.length() > 0) {
        campos += ",";
    }
    campos += "[\"";
    campos += nome;
    campos += "\",\"";
    campos += valor;
    campos += "\"]";
}

void FuegoAuto::finalizarTeste(String &campos) {
    const bool giro = TESTES[_teste].id == BUSCA_GIRO_ANGULO;
    const bool rumo = TESTES[_teste].id == BUSCA_MANTER_RUMO;

    if(!_imuOk) {
        campo(campos, "erro", "sem giroscopio");
    }
    else if(rumo) {
        // Parar pelo botão é o fim normal deste teste.
        campo(campos, "erro max", String(_erroMax, 1));
        campo(campos, "erro final", String(_anguloFreada, 1));
        campo(campos, "ms", String(_duracaoMs));
        campo(campos, "Kp", String(RUMO_KP.valor()));
        campo(campos, "vmax", String(RUMO_VEL_MAX.valor()));
        campo(campos, "vmin", String(RUMO_VEL_MIN.valor()));
        campo(campos, "tol", String(RUMO_TOLERANCIA.valor()));
    }
    else if(_interrompido) {
        campo(campos, "fim", "interrompido");
    }
    else if(giro) {
        campo(campos, "alvo", String(ANGULO_ALVO.valor()));
        campo(campos, "vel. freada", String(_velFreada, 0));
        campo(campos, "ang. freada", String(_anguloFreada, 1));
        campo(campos, "ang. final", String(_anguloGraus, 1));
        campo(campos, "fim", _chegou ? "chegou" : "tempo max");
        campo(campos, "ms", String(_duracaoMs));
        campo(campos, "Kp", String(KP.valor()));
        campo(campos, "Kd", String(KD.valor()));
        campo(campos, "vmax", String(VEL_MAX.valor()));
        campo(campos, "vmin", String(VEL_MIN.valor()));
        campo(campos, "tol", String(TOLERANCIA.valor()));
    }
    else {
        campo(campos, "cm", String(DISTANCIA_CM.valor()));
        campo(campos, "ms andando", String(_duracaoMs));
        campo(campos, "rumo freada", String(_anguloFreada, 1));
        campo(campos, "rumo final", String(_anguloGraus, 1));
        campo(campos, "vel", String(VEL_ANDAR.valor()));
        campo(campos, "mm/s", String(VEL_MEDIDA_MMS.valor()));
        campo(campos, "atraso", String(ATRASO_ARRANCADA_MS.valor()));
        campo(campos, "Kp rumo", String(KP_RUMO.valor()));
    }
    if(_imuOk && _desvioZ > DESVIO_MAX_CALIBRACAO_DPS) {
        campo(campos, "aviso", "mexeu ao calibrar");
    }

    // O próximo movimento, teste ou largada, começa do zero.
    _fase = Fase::Esperando;
}

String FuegoAuto::getSensorStatusJSON() {
    String json = "{";
    json += "\"BMI088 (1 = ok)\": " + String(_imuOk ? 1 : 0);
    if(_imuOk) {
        // Sem descontar o zero: a calibração só roda quando a config chega.
        // Serve pra conferir o sinal: anti-horário à mão = positivo.
        json += ", \"Giro Z (dps)\": " + String(lerZBruto(), 1);
    }
    json += "}";
    return json;
}
