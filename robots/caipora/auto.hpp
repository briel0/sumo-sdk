#pragma once
#include "CombatStrategy.hpp"
#include "LDR.hpp"
#include "MotionPlayer.hpp"
#include "Parametros.hpp"
#include "RobotTypes.hpp"
#include "ToFSensor.hpp"

// Ids de busca que chegam do site (AutoStrategy::busca).
// As OFENSIVAS sao as mesmas buscas; so muda o que o robo faz sem alvo
// nenhum a vista (ver _velSemAlvo).
enum Busca : int {
    BUSCA_RAPIDA = 2, // RAPIDA DEFENSIVA
    BUSCA_LENTA = 3,  // LENTA DEFENSIVA
    BUSCA_RAPIDA_OFENSIVA = 4,
    BUSCA_LENTA_OFENSIVA = 5,
};

// Buscas que aparecem no site, na ordem do site: o id (do enum acima) e o
// nome. Para adicionar uma, crie o id no enum, trate ele no configure() do
// auto.cpp e acrescente uma linha aqui.
static constexpr OpcaoBusca BUSCAS[] = {
    {BUSCA_RAPIDA, "Rápida Defensiva"},
    {BUSCA_LENTA, "Lenta Defensiva"},
    {BUSCA_RAPIDA_OFENSIVA, "Rápida Ofensiva"},
    {BUSCA_LENTA_OFENSIVA, "Lenta Ofensiva"},
};

class CaiporaAuto : public CombatStrategy {
  public:
    static constexpr int PIN_LDR = 39;
    static constexpr int PIN_XSHUT_FRENTE_ESQ = 15;
    static constexpr int PIN_XSHUT_LATERAL_ESQ = 4;
    static constexpr int PIN_XSHUT_FRENTE_DIR = 27;
    static constexpr int PIN_XSHUT_LATERAL_DIR = 14;

    CaiporaAuto(Drive &drive, WeaponSystem &weapons);
    void init() override;
    void configure(const AutoStrategy &cfg) override;
    void engage() override;
    String getSensorStatusJSON() override;

  private:
    LDR _ldr;
    ToFSensor _vlFrenteEsq;
    ToFSensor _vlLateralEsq;
    ToFSensor _vlFrenteDir;
    ToFSensor _vlLateralDir;
    MotionPlayer _player;

    Direction _ultimoLado = Direction::Left;

    // Resultado do init() de cada VL53L0X (igual _toFOk do ArruelaAuto). Se um
    // sensor não subiu (ou nunca vai subir por crosstalk entre os 4 no mesmo
    // barramento), a busca/telemetria ignora ele em vez de chamar
    // hasTargetWithin()/readRaw() num sensor morto e arriscar o timeout de
    // 500ms (ToFSensor::init()) travando o engage() inteiro.
    bool _frenteEsqOk = false;
    bool _lateralEsqOk = false;
    bool _frenteDirOk = false;
    bool _lateralDirOk = false;

    // Busca padrão igual à do Arruela: os VL laterais fazem o papel dos JS40F
    // esq/dir (giram o robô na direção de quem viu algo), e o LDR faz o papel do
    // JS40F frontal — abaixo do limiar (algo bloqueando a luz de cima) é alvo na
    // cara, ataca com tudo.
    static constexpr uint16_t LIMIAR_BUSCA_MM = 250;
    static inline Parametro LIMIAR_LDR{"Sensores", "Limiar do LDR (ADC)", "ldr", 300, 0, 4095};
    static constexpr int VEL_BUSCA_CUIDADOSA = 40;
    static inline Parametro VEL_ATAQUE{"Ataque", "Ataque (%)", "vel_ataque", 100, 0, 100};

    // Espaçamento entre leituras dos VL. readRangeContinuousMillimeters() gira no
    // I2C até sair amostra nova — ler os quatro todo frame prenderia o loop.
    static inline Parametro INTERVALO_TOF_MS{"Sensores", "Intervalo entre leituras dos VL (ms)", "tof_ms", 25, 21,
                                             1000};
    unsigned long _ultimaLeituraToF = 0;

    // Última distância raw (mm) de cada VL. SEM_LEITURA_MM enquanto não leu ou
    // se o sensor falhou no init() — fica acima de qualquer limiar de detecção.
    static constexpr uint16_t SEM_LEITURA_MM = UINT16_MAX;
    uint16_t _leituraFrenteEsq = SEM_LEITURA_MM;
    uint16_t _leituraLateralEsq = SEM_LEITURA_MM;
    uint16_t _leituraFrenteDir = SEM_LEITURA_MM;
    uint16_t _leituraLateralDir = SEM_LEITURA_MM;

    // Sem alvo a vista: a DEFENSIVA fica parada esperando (0), a OFENSIVA
    // avanca reto nessa velocidade. Escolhido no configure().
    static inline Parametro VEL_OFENSIVA{"Busca", "Avanco sem alvo nas ofensivas (%)", "vel_ofensiva", 50, 0, 100};
    int _velSemAlvo = 0;

    // Mesmo esquema do ArruelaAuto: o configure() escolhe a função uma única vez
    // e o engage() só desreferencia o ponteiro.
    using BuscaFn = void (CaiporaAuto::*)(uint16_t leituraFrenteEsq, uint16_t leituraLateralEsq,
                                          uint16_t leituraFrenteDir, uint16_t leituraLateralDir, int leituraLdr);
    BuscaFn _buscaAtual = &CaiporaAuto::buscaRapida;

    void buscaRapida(uint16_t leituraFrenteEsq, uint16_t leituraLateralEsq, uint16_t leituraFrenteDir,
                     uint16_t leituraLateralDir, int leituraLdr);
    void buscaLenta(uint16_t leituraFrenteEsq, uint16_t leituraLateralEsq, uint16_t leituraFrenteDir,
                    uint16_t leituraLateralDir, int leituraLdr);
};

// O main_auto.cpp cria a estratégia por este nome.
using ActiveAuto = CaiporaAuto;
