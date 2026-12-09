#pragma once
#include "CombatStrategy.hpp"
#include "JS40F.hpp"
#include "MotionPlayer.hpp"
#include "QRE1113.hpp"
#include "RobotTypes.hpp"
#include "ToFSensor.hpp"

// Ids de busca que chegam do site (AutoStrategy::busca).
enum Busca : int {
    BUSCA_PADRAO = 1,
    BUSCA_LENTA = 2,
    BUSCA_TOF = 3,
    BUSCA_GATO_PRETO = 4,
    BUSCA_BALA_TENSA = 5,
    BUSCA_PINBALL = 6,
    BUSCA_PINBALL_ASA = 7,
};

// Buscas que aparecem no site, na ordem do site: o id (do enum acima) e o
// nome. Para adicionar uma, crie o id no enum, trate ele no configure() do
// auto.cpp e acrescente uma linha aqui.
static constexpr OpcaoBusca BUSCAS[] = {
    {BUSCA_PADRAO, "BUSCA PADRÃO"},           {BUSCA_LENTA, "BUSCA LENTA"},
    {BUSCA_TOF, "BUSCA POR DISTÂNCIA"},       {BUSCA_GATO_PRETO, "BUSCA GATO PRETO"},
    {BUSCA_BALA_TENSA, "BUSCA BALA TENSA"},   {BUSCA_PINBALL, "BUSCA PINBALL"},
    {BUSCA_PINBALL_ASA, "BUSCA PINBALL ASA"},
};

class ArruelaAuto : public CombatStrategy {
  public:
    ArruelaAuto(Drive &drive, WeaponSystem &weapons);
    void init() override;
    void configure(const AutoStrategy &cfg) override;
    void engage() override;
    String getSensorStatusJSON() override;

  private:
    // Apenas declarando a existência deles.
    JS40F _sensorEsq;
    JS40F _sensorDir;
    JS40F _sensorFrontal;
    ToFSensor _sensorDistancia;

    // Borda do dojo: dois QRE1113 analogicos, um por lado da frente.
    QRE1113 _linhaEsq;
    QRE1113 _linhaDir;

    // Toca as fugas de borda (e a curvinha da BALA TENSA). E o unico dono dos
    // motores enquanto estiver ativo, inclusive por cima da busca escolhida no
    // site.
    MotionPlayer _player;

    Direction _ultimoLado = Direction::Left;

    static constexpr int VEL_BUSCA_GIRO = 65;  // BUSCA PADRAO: varre rapido
    static constexpr int VEL_BUSCA_LENTA = 55; // BUSCA LENTA: demora em cima do alvo
    static constexpr int VEL_PINBALL = 45;     // BUSCA PINBALL: avanco reto enquanto nao ve ninguem
    static constexpr int VEL_ATAQUE_MAX = 100;
    static constexpr int VEL_ATAQUE_REDUZIDA = 60;

    // BUSCA_TOF: so ataca com o VL53L0X enxergando alvo abaixo deste limiar.
    static constexpr uint16_t LIMIAR_TOF_MM = 200;

    // Espacamento entre leituras do ToF. Precisa ser maior que o orcamento de
    // 20ms configurado no ToFSensor, senao a leitura gira no I2C esperando amostra.
    static constexpr unsigned long INTERVALO_TOF_MS = 25;

    unsigned long _ultimaLeituraToF = 0;

    bool _toFViuAlvo = false;
    // Resultado do init() do VL53L0X. Se o sensor nao subiu, a BUSCA_TOF nunca
    // atacaria (todo hasTargetWithin() daria timeout), entao o configure() a recusa.
    bool _toFOk = false;

    // BUSCA_GATO_PRETO: por esse tanto de tempo so alinha com os JS40F (sem
    // atacar pelo frontal) — a espera so quebra antes se o VL53L0X confirmar
    // alvo dentro do limiar, disparando o ataque na hora. Esgotada a janela
    // sem confirmacao, entrega a luta pra BUSCA_PADRAO.
    static constexpr unsigned long DURACAO_GATO_PRETO_MS = 2000;
    static constexpr uint16_t LIMIAR_GATO_PRETO_MM = 380;
    unsigned long _inicioGatoPreto = 0;

    // BUSCA_PINBALL_ASA: ate bater esse tanto de vezes na linha, ignora os
    // JS40F e so anda reto rebatendo na borda; dai em diante vira a PINBALL.
    // _batidasLinha conta cada fuga de borda que comeca (o engage soma).
    static constexpr int BATIDAS_PINBALL_ASA = 3;
    int _batidasLinha = 0;

    // Cada busca do site e uma funcao propria com esta assinatura, e ela recebe o
    // frame inteiro — inclusive viuFrente. Isso e de proposito: quando atacar e
    // decisao do modo, nao regra global, e e o que deixa a BUSCA_TOF ignorar o
    // JS40F frontal. O configure() escolhe a funcao uma unica vez; o engage()
    // so desreferencia o ponteiro, entao nao existe switch de id dentro do loop.
    using BuscaFn = void (ArruelaAuto::*)(bool viuEsq, bool viuDir, bool viuFrente);
    BuscaFn _buscaAtual = &ArruelaAuto::buscaPadrao;

    void buscaPadrao(bool viuEsq, bool viuDir, bool viuFrente);
    void buscaLenta(bool viuEsq, bool viuDir, bool viuFrente);
    void buscaPinball(bool viuEsq, bool viuDir, bool viuFrente);
    void buscaPinballAsa(bool viuEsq, bool viuDir, bool viuFrente);
    void buscaToF(bool viuEsq, bool viuDir, bool viuFrente);
    void buscaGatoPreto(bool viuEsq, bool viuDir, bool viuFrente);

    // BUSCA_BALA_TENSA: mesma deteccao da BUSCA_TOF (reaproveita LIMIAR_TOF_MM,
    // INTERVALO_TOF_MS e o cache _ultimaLeituraToF/_toFViuAlvo), mas em vez de
    // atacar reto na confirmacao ela dispara uma MACRO_CURVINHA (Config.hpp)
    // pro ultimo lado conhecido, via _player.
    void buscaBalaTensa(bool viuEsq, bool viuDir, bool viuFrente);

    void ataque(bool viuEsq, bool viuDir, bool viuFrente);
};
// O main_auto.cpp cria a estratégia por este nome.
using ActiveAuto = ArruelaAuto;
