#pragma once
#include "CombatStrategy.hpp"
#include "JS40F.hpp"
#include "MotionPlayer.hpp"
#include "Parametros.hpp"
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

// Retrato dos sensores de busca num ciclo do engage(). Toda busca recebe o
// mesmo retrato, entao nenhuma le sensor por conta propria.
struct Leitura {
    bool esq;
    bool dir;
    bool frente;
    // Ultima distancia do VL53L0X em mm. Fica em ToFSensor::INVALID_READING_MM
    // quando o sensor nao subiu, a busca nao usa ToF ou a medicao falhou — acima
    // de qualquer limiar, entao "distMm < limiar" ja descarta tudo isso.
    uint16_t distMm;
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

    // BUSCA PADRAO: varre rapido
    static inline Parametro VEL_BUSCA_GIRO{"Busca", "Giro da busca padrao (%)", "vel_giro", 65, 0, 100};
    // BUSCA LENTA: demora em cima do alvo
    static inline Parametro VEL_BUSCA_LENTA{"Busca", "Giro da busca lenta (%)", "vel_lenta", 55, 0, 100};
    // BUSCA PINBALL: avanco reto enquanto nao ve ninguem
    static inline Parametro VEL_PINBALL{"Busca", "Avanco do pinball (%)", "vel_pinball", 45, 0, 100};
    static inline Parametro VEL_ATAQUE_MAX{"Ataque", "Ataque (%)", "vel_ataque", 100, 0, 100};
    static inline Parametro VEL_ATAQUE_REDUZIDA{"Ataque", "Roda de dentro na correcao (%)", "vel_ataque_red", 60, 0, 100};

    // BUSCA_TOF: so ataca com o VL53L0X enxergando alvo abaixo deste limiar.
    static inline Parametro LIMIAR_TOF_MM{"Sensores", "Distancia de ataque do ToF (mm)", "tof_mm", 200, 0, 2000};

    // Espacamento entre leituras do ToF. Precisa ser maior que o orcamento de
    // 20ms configurado no ToFSensor, senao a leitura gira no I2C esperando amostra.
    static inline Parametro INTERVALO_TOF_MS{"Sensores", "Intervalo entre leituras do ToF (ms)", "tof_ms", 25, 21, 1000};

    // Cache da leitura espacada do ToF: o engage() so le de novo depois de
    // INTERVALO_TOF_MS. Guarda a distancia crua, e nao "viu alvo", porque cada
    // busca compara com o proprio limiar (GATO PRETO usa outro).
    unsigned long _ultimaLeituraToF = 0;
    uint16_t _distanciaMm = ToFSensor::INVALID_READING_MM;

    // Resultado do init() do VL53L0X. Se o sensor nao subiu, toda leitura
    // esperaria o timeout do I2C, entao o engage() nem le, e as buscas que
    // dependem dele caem na PADRAO por conta propria.
    bool _toFOk = false;

    // BUSCA_GATO_PRETO: por esse tanto de tempo so alinha com os JS40F (sem
    // atacar pelo frontal) — a espera so quebra antes se o VL53L0X confirmar
    // alvo dentro do limiar, disparando o ataque na hora. Esgotada a janela
    // sem confirmacao, entrega a luta pra BUSCA_PADRAO.
    static inline Parametro DURACAO_GATO_PRETO_MS{"Busca", "Gato preto: duracao (ms)", "gato_ms", 2000, 0, 20000};
    static inline Parametro LIMIAR_GATO_PRETO_MM{"Busca", "Gato preto: distancia (mm)", "gato_mm", 380, 0, 2000};
    unsigned long _inicioGatoPreto = 0;

    // BUSCA_PINBALL_ASA: ate bater esse tanto de vezes na linha, ignora os
    // JS40F e so anda reto rebatendo na borda; dai em diante vira a PINBALL.
    // _batidasLinha conta cada fuga de borda que comeca (o engage soma).
    static constexpr int BATIDAS_PINBALL_ASA = 3;
    int _batidasLinha = 0;

    // Cada busca do site e uma funcao propria com esta assinatura, e ela recebe o
    // retrato inteiro — inclusive o frontal. Isso e de proposito: quando atacar e
    // decisao do modo, nao regra global, e e o que deixa a BUSCA_TOF ignorar o
    // JS40F frontal. O configure() acha a funcao no BUSCAS uma unica vez; o
    // engage() so desreferencia o ponteiro.
    using BuscaFn = void (ArruelaAuto::*)(const Leitura &l);
    BuscaFn _buscaAtual = &ArruelaAuto::buscaPadrao;

    void buscaPadrao(const Leitura &l);
    void buscaLenta(const Leitura &l);
    void buscaPinball(const Leitura &l);
    void buscaPinballAsa(const Leitura &l);
    void buscaToF(const Leitura &l);
    void buscaGatoPreto(const Leitura &l);

    // BUSCA_BALA_TENSA: mesma deteccao da BUSCA_TOF (LIMIAR_TOF_MM), mas em vez
    // de atacar reto na confirmacao ela dispara uma MACRO_CURVINHA (Config.hpp)
    // pro ultimo lado conhecido, via _player.
    void buscaBalaTensa(const Leitura &l);

    // So as buscas que olham o ToF pagam a leitura no I2C. Compara o ponteiro
    // em vez de guardar um flag, entao o GATO PRETO para de ler sozinho quando
    // passa a luta pra PADRAO.
    bool buscaUsaToF() const;

    // Varredura comum a todas as buscas quando nao ha alvo na frente: lateral
    // orienta o giro, sem nada gira pro ultimo lado conhecido.
    void girarProcurando(const Leitura &l, int vel);

    void ataque(const Leitura &l);

  public:
    // Buscas que aparecem no site, na ordem do site: id (do enum la em cima),
    // nome e a funcao que roda. Para adicionar uma: crie o id no enum, escreva a
    // funcao no auto.cpp e acrescente uma linha aqui. A primeira linha e a
    // padrao: id desconhecido cai nela (escolherBusca).
    static constexpr OpcaoBuscaFn<BuscaFn> BUSCAS[] = {
        {BUSCA_PADRAO, "Busca Padrão", &ArruelaAuto::buscaPadrao},
        {BUSCA_LENTA, "Busca Lenta", &ArruelaAuto::buscaLenta},
        {BUSCA_TOF, "Busca por Distância", &ArruelaAuto::buscaToF},
        {BUSCA_GATO_PRETO, "Busca Gato Preto", &ArruelaAuto::buscaGatoPreto},
        {BUSCA_BALA_TENSA, "Busca Bala Tensa", &ArruelaAuto::buscaBalaTensa},
        {BUSCA_PINBALL, "Busca Pinball", &ArruelaAuto::buscaPinball},
        {BUSCA_PINBALL_ASA, "Busca Pinball Asa", &ArruelaAuto::buscaPinballAsa},
    };
};
// O main_auto.cpp cria a estratégia por este nome.
using ActiveAuto = ArruelaAuto;
