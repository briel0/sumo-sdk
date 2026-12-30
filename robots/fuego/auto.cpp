#include "auto.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "WeaponSystem.hpp"
#include <Arduino.h>
#include <Wire.h>
#include <math.h>

FuegoAuto::FuegoAuto(Drive &drive, WeaponSystem &weapons)
    : CombatStrategy(drive, weapons), _imu(Config::IMU_ACCEL_ADDR, Config::IMU_GYRO_ADDR),
      _linhaEsq(Config::PIN_LINHA_ESQ, Config::LINHA_THRESHOLD_ESQ.referencia()),
      _linhaDir(Config::PIN_LINHA_DIR, Config::LINHA_THRESHOLD_DIR.referencia()) {}

void FuegoAuto::init() {
    _linhaEsq.init();
    _linhaDir.init();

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
    _accelOk = _imu.initAccel();
    if(!_accelOk) {
        Serial.println("[FUEGO] AVISO: acelerometro nao subiu. O teste de distancia fica sem a estimativa.");
    }
    _fase = Fase::Esperando;
}

void FuegoAuto::configure(const AutoStrategy &cfg) {
    _buscaAtual = escolherBusca(BUSCAS, cfg.busca).fn;
    _ladoSiteDireito = cfg.lado == Lado::Direita;
    _semCruzeiro = _ignorarLinha = _ignorarQueda = _ignorarRampa = false;
    _abrirComRota = cfg.macro == ABERTURA_ROTA;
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
    double somaX = 0;
    double somaY = 0;
    double somaAx = 0;
    double somaAy = 0;
    uint32_t nAccel = 0;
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
        // O lerZBruto() já leu os três eixos.
        somaX += _imu.gyroX_dps();
        somaY += _imu.gyroY_dps();
        n++;
        // Um a cada 5 ciclos = 400 Hz.
        if(_accelOk && n % 5 == 0) {
            _imu.readAccel();
            somaAx += _imu.accelX_mss();
            somaAy += _imu.accelY_mss();
            nAccel++;
        }
    }
    _zeroAx = nAccel ? somaAx / nAccel : 0;
    _zeroAy = nAccel ? somaAy / nAccel : 0;
    _zeroZ = n ? soma / n : 0;
    _zeroX = n ? somaX / n : 0;
    _zeroY = n ? somaY / n : 0;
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
    if(_abrirComRota) {
        abrirComRota();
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
        _vx = _vy = _x = _y = 0;
        _passo = Passo::Cruzeiro;
        _proximoDireito = _ladoSiteDireito;
        _passoRota = PassoRota::Comecar;
        _trecho = 0;
        _fimRota = "";
        _rumoAlvo = 0;
        _batidas = 0;
        _fimGiroMs = 0;
        _quedas = 0;
        _rampas = 0;
        _maiorSubida = 0;
        _inclinacao = 0;
        zerarJanela();
        _ultimoAccelUs = _inicioAccelUs = agora;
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
    integrarInclinacao((agora - _ultimaLeituraUs) * 1e-6);
    _ultimaLeituraUs = agora;
    integrarAccel(agora);
    return true;
}

void FuegoAuto::integrarAccel(uint32_t agora) {
    if(!_accelOk || agora - _ultimoAccelUs < PERIODO_ACCEL_US) {
        return;
    }
    double dt = (agora - _ultimoAccelUs) * 1e-6;
    _ultimoAccelUs = agora;
    _imu.readAccel();
    _vx += (_imu.accelX_mss() - _zeroAx) * dt;
    _vy += (_imu.accelY_mss() - _zeroAy) * dt;
    _x += _vx * dt;
    _y += _vy * dt;
}

// Só vale com o robô já parado: a velocidade que sobrou na conta é erro.
// Supondo um erro constante na aceleração, ele deslocou a posição em
// velocidade_que_sobrou x tempo / 2. Usa o módulo de X e Y, então não importa
// como o módulo está virado no chassi (o teste anda em linha reta).
double FuegoAuto::distanciaAccelCm() {
    double t = (_ultimoAccelUs - _inicioAccelUs) * 1e-6;
    double x = _x - _vx * t / 2;
    double y = _y - _vy * t / 2;
    return sqrt(x * x + y * y) * 100;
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

    comandarGiro(ANGULO_ALVO);
}

void FuegoAuto::comandarGiro(double alvo) {
    double erro = alvo - _anguloGraus;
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

unsigned long FuegoAuto::msParaAndar(int cm) {
    return ATRASO_ARRANCADA_MS + (unsigned long)cm * 10000UL / VEL_MEDIDA_MMS;
}

void FuegoAuto::andarNoRumo(int vel) {
    // Mesma correção do Andar por Distância; vale também de ré.
    int correcao = (int)lround((_anguloGraus - _rumoAlvo) * KP_RUMO / 10.0);
    _drive.setSpeed(constrain(vel + correcao, -100, 100), constrain(vel - correcao, -100, 100));
}

void FuegoAuto::zerarJanela() {
    for(float &amostra : _janela) {
        amostra = _inclinacao;
    }
    _janelaPos = 0;
    _janelaMs = millis();
}

void FuegoAuto::integrarInclinacao(double dt) {
    double inclinando = QUEDA_EIXO == 0 ? _imu.gyroX_dps() - _zeroX : _imu.gyroY_dps() - _zeroY;
    if(QUEDA_INVERTIDA) {
        inclinando = -inclinando;
    }
    _inclinacao += inclinando * dt;
}

void FuegoAuto::amostrarSensores() {
    const uint32_t agoraUs = micros();
    if(!_imuOk || agoraUs - _amostraUs < 2000) {
        return;
    }
    const uint32_t passou = agoraUs - _amostraUs;
    _amostraUs = agoraUs;
    _imu.readGyro();
    // Primeira chamada, ou depois de um intervalo sem ler: recomeça.
    if(passou > 100000) {
        zerarJanela();
        return;
    }
    integrarInclinacao(passou * 1e-6);

    const unsigned long agora = millis();
    const unsigned long decimo = agora / 100;
    // Limpa os décimos que ficaram pra trás desde a última amostra.
    for(int i = 0; i < PICOS && _picoDecimo != decimo; i++) {
        _picos[++_picoDecimo % PICOS] = 0;
        _picosSubida[_picoDecimo % PICOS] = 0;
    }
    _picoDecimo = decimo;
    const Variacao v = variacao(agora);
    float &pico = _picos[decimo % PICOS];
    pico = max(pico, (float)v.queda);
    float &picoSubida = _picosSubida[decimo % PICOS];
    picoSubida = max(picoSubida, (float)v.subida);
}

FuegoAuto::Variacao FuegoAuto::variacao(unsigned long agora) {
    float menor = _inclinacao;
    float maior = _inclinacao;
    for(float amostra : _janela) {
        menor = min(menor, amostra);
        maior = max(maior, amostra);
    }
    if(agora - _janelaMs >= QUEDA_AMOSTRA_MS) {
        _janelaMs = agora;
        _janela[_janelaPos] = _inclinacao;
        _janelaPos = (_janelaPos + 1) % QUEDA_AMOSTRAS;
    }
    return {_inclinacao - menor, maior - _inclinacao};
}

void FuegoAuto::buscaLinha() {
    if(!avancarLeitura()) {
        return;
    }

    const unsigned long agora = millis();
    const bool esq = !_ignorarLinha && _linhaEsq.hasWhiteLine();
    const bool dir = !_ignorarLinha && _linhaDir.hasWhiteLine();

    // A queda e a linha vencem tudo, a queda primeiro; depois vem a rampa. Durante a ré só completa quais
    // sensores viram, sem mudar quem foi o primeiro; no giro é tudo ignorado.
    if(_passo == Passo::Recuo) {
        if(!_viuEsq && !_viuDir && esq != dir) {
            _primeiro = esq ? -1 : 1;
        }
        _viuEsq |= esq;
        _viuDir |= dir;
        // Ainda no branco: a distância da ré só começa a contar quando sair.
        if((esq || dir) && agora - _recuoMs < RECUO_MAX_MS) {
            _passoMs = agora;
        }
    }
    else if(_passo != Passo::Giro) {
        const Variacao v = variacao(agora);
        const bool empurrando = _passo == Passo::Rampa;
        // Reagindo à rampa, a frente voltar ao chão não é queda: só conta se
        // passar de onde estava antes de subir.
        const double caiu = empurrando ? _inclinacao - _baseRampa : v.queda;
        const bool queda = !_ignorarQueda && QUEDA_GRAUS > 0 && caiu > QUEDA_GRAUS;
        _maiorSubida = max(_maiorSubida, v.subida);
        if(queda || esq || dir) {
            _viuEsq = esq;
            _viuDir = dir;
            _primeiro = esq == dir ? 0 : (esq ? -1 : 1);
            _repetiu = _fimGiroMs != 0 && agora - _fimGiroMs < REPETIU_MS;
            _passo = Passo::Recuo;
            _passoMs = _recuoMs = agora;
            _rumoAlvo = _anguloGraus;
            if(queda) {
                _quedas++;
            }
            else {
                _batidas++;
            }
        }
        else if(!empurrando && !_ignorarRampa && RAMPA_GRAUS > 0 && v.subida > RAMPA_GRAUS) {
            _passo = Passo::Rampa;
            _passoMs = agora;
            _baseRampa = _inclinacao + v.subida;
            _rampas++;
        }
    }

    switch(_passo) {
        case Passo::Recuo:
            if(agora - _passoMs < msParaAndar(LINHA_RECUO_CM)) {
                andarNoRumo(-VEL_ANDAR);
                return;
            }
            {
                // Ângulo positivo = esquerda.
                bool paraDireita = _primeiro < 0;
                if(_primeiro == 0) {
                    if(_repetiu) {
                        paraDireita = _ultimoDireito;
                    }
                    else {
                        paraDireita = _proximoDireito;
                        _proximoDireito = !_proximoDireito;
                    }
                }
                _ultimoDireito = paraDireita;
                // Os dois, ou só a queda: chegou de frente.
                const int graus = _viuEsq == _viuDir ? LINHA_GIRO_DOIS.valor() : LINHA_GIRO_GRAUS.valor();
                _rumoAlvo = _anguloGraus + (paraDireita ? -graus : graus);
            }
            _passo = Passo::Giro;
            _passoMs = agora;
            return;

        case Passo::Giro:
            if(fabs(_rumoAlvo - _anguloGraus) > TOLERANCIA &&
               agora - _passoMs < (unsigned long)TEMPO_MAX_MS.valor()) {
                comandarGiro(_rumoAlvo);
                return;
            }
            _passo = Passo::Cruzeiro;
            _fimGiroMs = agora;
            // O que inclinou durante a manobra não conta.
            zerarJanela();
            return;

        case Passo::Rampa: {
            const unsigned long passou = agora - _passoMs;
            const unsigned long re = RAMPA_MS.valor();
            if(passou < re + AVANCO_MS.valor()) {
                andarNoRumo(passou < re ? RAMPA_VEL.valor() : AVANCO_VEL.valor());
                return;
            }
            _passo = Passo::Cruzeiro;
            zerarJanela();
            return;
        }

        case Passo::Cruzeiro:
            // Nos testes espera parado: só a inclinação mexe nele.
            if(_semCruzeiro) {
                _drive.setSpeed(0, 0);
            }
            else {
                andarNoRumo(LINHA_VEL_CRUZEIRO);
            }
            return;
    }
}

void FuegoAuto::definirRota(const TrechoRota *trechos, size_t quantos) {
    _numTrechos = min(quantos, MAX_TRECHOS_ROTA);
    for(size_t i = 0; i < _numTrechos; i++) {
        _rota[i] = trechos[i];
    }
}

void FuegoAuto::executarRota() {
    if(avancarLeitura() && percorrerRota()) {
        terminar();
    }
}

void FuegoAuto::abrirComRota() {
    if(!avancarLeitura() || !percorrerRota()) {
        return;
    }
    Serial.printf("[FUEGO] Abertura pela rota: %s. Comecando a busca.\n", _fimRota);
    _abrirComRota = false;
    // Só a Busca Linha sabe sair da borda: com outra busca, linha ou queda
    // encerram aqui.
    if(_buscaAtual != &FuegoAuto::buscaLinha && (strcmp(_fimRota, "linha") == 0 || strcmp(_fimRota, "queda") == 0)) {
        terminar();
        return;
    }
    // O rumo em que a rota deixou o robô vira o zero da busca.
    _anguloGraus -= _rumoAlvo;
    _rumoAlvo = 0;
    _inicioMs = millis();
    // Queda: a janela fica, pra busca ver a mesma queda e dar ré. Linha: os QRE
    // ainda estão nela.
    if(strcmp(_fimRota, "rampa") == 0) {
        _passo = Passo::Rampa;
        _passoMs = millis();
        _rampas++;
    }
    else if(strcmp(_fimRota, "queda") != 0) {
        zerarJanela();
    }
}

bool FuegoAuto::percorrerRota() {
    if(_trecho >= _numTrechos) {
        _fimRota = "sem rota";
        return true;
    }

    const unsigned long agora = millis();
    const TrechoRota &trecho = _rota[_trecho];

    // As paradas usam setSpeed(0, 0) e não brake(): o brake() não atualiza a
    // última velocidade do Drive, e o próximo comando igual seria ignorado.
    switch(_passoRota) {
        case PassoRota::Comecar:
            // O rumo é acumulado desde a largada: o erro de um giro não passa
            // pro seguinte.
            _rumoAlvo += trecho.giro;
            _passoRota = PassoRota::Girar;
            _passoMs = agora;
            return false;

        case PassoRota::Girar:
            if(fabs(_rumoAlvo - _anguloGraus) > TOLERANCIA) {
                if(agora - _passoMs >= (unsigned long)TEMPO_MAX_MS.valor()) {
                    _fimRota = "giro travou";
                    _rumoAlvo = _anguloGraus;
                    return true;
                }
                comandarGiro(_rumoAlvo);
                return false;
            }
            _drive.setSpeed(0, 0);
            _passoRota = PassoRota::Assentar;
            _passoMs = agora;
            return false;

        case PassoRota::Assentar:
            if(agora - _passoMs < (unsigned long)ROTA_PAUSA_MS.valor()) {
                return false;
            }
            zerarJanela();
            _passoRota = PassoRota::Andar;
            _passoMs = agora;
            return false;

        case PassoRota::Andar:
            if(trecho.cm > 0) {
                const Variacao v = variacao(agora);
                const bool queda = QUEDA_GRAUS > 0 && v.queda > QUEDA_GRAUS;
                if(queda || _linhaEsq.hasWhiteLine() || _linhaDir.hasWhiteLine()) {
                    _fimRota = queda ? "queda" : "linha";
                    return true;
                }
                // Rampado no meio da abertura: larga o desenho e acelera. Só
                // com a Busca Linha, que é quem sabe o que fazer depois.
                if(_abrirComRota && _buscaAtual == &FuegoAuto::buscaLinha && RAMPA_GRAUS > 0 &&
                   v.subida > RAMPA_GRAUS) {
                    _fimRota = "rampa";
                    _baseRampa = _inclinacao + v.subida;
                    return true;
                }
            }
            if(trecho.cm != 0 && agora - _passoMs < msParaAndar(abs(trecho.cm))) {
                andarNoRumo(trecho.cm > 0 ? VEL_ANDAR.valor() : -VEL_ANDAR.valor());
                return false;
            }
            _drive.setSpeed(0, 0);
            _passoRota = PassoRota::Parar;
            _passoMs = agora;
            return false;

        case PassoRota::Parar:
            if(agora - _passoMs < (unsigned long)ROTA_PAUSA_MS.valor()) {
                return false;
            }
            _passoRota = PassoRota::Comecar;
            if(++_trecho >= _numTrechos) {
                _fimRota = "completa";
                return true;
            }
            return false;
    }
    return false;
}

size_t FuegoAuto::numTestes() const {
    return sizeof(TESTES) / sizeof(TESTES[0]);
}

const char *FuegoAuto::nomeTeste(size_t i) const {
    return TESTES[i].nome;
}

void FuegoAuto::iniciarTeste(size_t i) {
    _teste = i;
    const int id = TESTES[i].id;
    _semCruzeiro = id == BUSCA_LINHA || id == TESTE_RAMPA;
    _ignorarLinha = _ignorarRampa = id == BUSCA_LINHA;
    _ignorarQueda = id == TESTE_RAMPA;
    _abrirComRota = false;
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
    const bool linha = TESTES[_teste].id == BUSCA_LINHA;

    if(!_imuOk) {
        campo(campos, "erro", "sem giroscopio");
    }
    else if(TESTES[_teste].id == BUSCA_ROTA) {
        const size_t feitos = min(_trecho, _numTrechos);
        campo(campos, "fim", _interrompido ? "interrompido" : _fimRota);
        campo(campos, "trechos", String(feitos) + " de " + String(_numTrechos));
        campo(campos, "ms", String(_duracaoMs));
        campo(campos, "erro de rumo", String(_anguloGraus - _rumoAlvo, 1));
        campo(campos, "vel", String(VEL_ANDAR.valor()));
        campo(campos, "mm/s", String(VEL_MEDIDA_MMS.valor()));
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
    else if(TESTES[_teste].id == TESTE_RAMPA) {
        campo(campos, "rampas", String(_rampas));
        campo(campos, "maior subida", String(_maiorSubida, 1));
        campo(campos, "limiar", String(RAMPA_GRAUS.valor()));
        campo(campos, "ms", String(_duracaoMs));
        campo(campos, "re pwm", String(RAMPA_VEL.valor()));
        campo(campos, "re ms", String(RAMPA_MS.valor()));
        campo(campos, "av pwm", String(AVANCO_VEL.valor()));
        campo(campos, "av ms", String(AVANCO_MS.valor()));
    }
    else if(linha) {
        // Parar pelo botão é o fim normal deste teste.
        campo(campos, "quedas", String(_quedas));
        campo(campos, "queda graus", String(QUEDA_GRAUS.valor()));
        campo(campos, "ms", String(_duracaoMs));
        campo(campos, "vel", String(LINHA_VEL_CRUZEIRO.valor()));
        campo(campos, "re cm", String(LINHA_RECUO_CM.valor()));
        campo(campos, "giro", String(LINHA_GIRO_GRAUS.valor()));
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
        if(_accelOk) {
            campo(campos, "cm acel", String(distanciaAccelCm(), 0));
        }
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
    json += ", \"Linha Esq\": " + String(_linhaEsq.readRaw());
    json += ", \"Linha Dir\": " + String(_linhaDir.readRaw());
    if(_imuOk) {
        // Sem descontar o zero: a calibração só roda quando a config chega.
        // Serve pra conferir o sinal: anti-horário à mão = positivo.
        float queda = 0;
        float subida = 0;
        for(int i = 0; i < PICOS; i++) {
            queda = max(queda, _picos[i]);
            subida = max(subida, _picosSubida[i]);
        }
        json += ", \"Queda no ultimo 1s (graus)\": " + String(queda, 1);
        json += ", \"Subida no ultimo 1s (graus)\": " + String(subida, 1);
        json += ", \"Giro Z (dps)\": " + String(lerZBruto(), 1);
        json += ", \"Giro X (dps)\": " + String(_imu.gyroX_dps(), 1);
        json += ", \"Giro Y (dps)\": " + String(_imu.gyroY_dps(), 1);
    }
    json += "}";
    return json;
}
