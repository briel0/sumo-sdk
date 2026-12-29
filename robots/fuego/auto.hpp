#pragma once
#include "CombatStrategy.hpp"
#include "ImuSensor.hpp"
#include "Parametros.hpp"
#include "RobotTypes.hpp"

// Ids de busca que chegam do site (AutoStrategy::busca).
enum Busca : int {
    BUSCA_GIRO_ANGULO = 1,
    BUSCA_ANDAR_DISTANCIA = 2,
    BUSCA_MANTER_RUMO = 3, // só teste do site, não é busca do AUTO
};

class FuegoAuto : public CombatStrategy {
  public:
    FuegoAuto(Drive &drive, WeaponSystem &weapons);
    void init() override;
    // Além da busca, calibra o zero do giroscópio: 2 s com o robô PARADO.
    void configure(const AutoStrategy &cfg) override;
    void engage() override;
    String getSensorStatusJSON() override;

    // Os mesmos movimentos das buscas, disparados pelo site com o resultado
    // na tela.
    size_t numTestes() const override;
    const char *nomeTeste(size_t i) const override;
    void iniciarTeste(size_t i) override;
    bool rodarTeste() override;
    void pararTeste() override;
    void finalizarTeste(String &campos) override;

  private:
    ImuSensor _imu;
    // Se o giroscópio não subiu no boot, o robô não gira: sem a medida, o giro
    // não teria como parar a não ser pelo tempo máximo.
    bool _imuOk = false;

    // GIRO POR ÂNGULO: gira no próprio eixo até ANGULO_ALVO e para. Controle
    // proporcional: velocidade = KP x o que falta, entre VEL_MIN e VEL_MAX. Se
    // passar do ponto, o erro troca de sinal e ele volta. Entrou na
    // TOLERANCIA, ou passou do TEMPO_MAX, freia e fica parado até reiniciar.
    // Ângulo positivo = anti-horário visto de cima.
    static inline Parametro ANGULO_ALVO{"Giro", "Angulo alvo (graus)", "giro_alvo", 90, -1080, 1080};
    // O KD desconta do comando a velocidade de giro: quanto mais rápido, mais
    // cedo freia, invertendo os motores se a conta mudar de sinal. 0 desliga.
    // Em décimos de % de motor por grau que falta: 20 = 2%/grau, então a 50
    // graus do alvo já vai no teto.
    static inline Parametro KP{"Giro", "Kp (decimos de % por grau)", "giro_kp", 20, 1, 200};
    // Em milésimos de % por grau/s: 60 = 6% a menos a cada 100 graus/s.
    static inline Parametro KD{"Giro", "Kd (milesimos de % por grau/s)", "giro_kd", 0, 0, 500};
    static inline Parametro VEL_MAX{"Giro", "Velocidade maxima (%)", "giro_vmax", 70, 0, 100};
    // Piso: abaixo disso o robô não sai do lugar. Depende do motor e do dohyo.
    static inline Parametro VEL_MIN{"Giro", "Velocidade minima (%)", "giro_vmin", 25, 0, 100};
    static inline Parametro TOLERANCIA{"Giro", "Tolerancia (graus)", "giro_tol", 2, 0, 45};
    // Segurança: roda patinando ou robô travado não deixa o giro rodar pra sempre.
    static inline Parametro TEMPO_MAX_MS{"Giro", "Tempo maximo (ms)", "giro_tmax", 3000, 500, 10000};

    // ANDAR POR DISTÂNCIA: anda pra frente por tempo, convertido de cm:
    //     tempo = ATRASO_ARRANCADA + distância / VEL_MEDIDA
    // e o giroscópio segura o rumo do começo (correção = KP_RUMO x desvio,
    // somada numa roda e tirada da outra). No fim, freia e fica parado.
    //
    // Calibração, na VEL_ANDAR que vai usar: mande 20 cm e meça quanto andou
    // (m1); mande 60 cm e meça de novo (m2), em cm. Com os valores atuais de
    // VEL_MEDIDA (v, mm/s) e ATRASO_ARRANCADA (t0, ms):
    //     t1 = t0 + 20 * 10000 / v              (ms que ele ficou andando)
    //     v_novo  = v * (m2 - m1) / 40
    //     t0_novo = t1 - m1 * 10000 / v_novo    (se der negativo, use 0)
    // Ex.: v = 500, t0 = 0, andou 15 e 52 cm -> v_novo = 462, t0_novo = 75.
    static inline Parametro DISTANCIA_CM{"Andar", "Distancia (cm)", "and_cm", 30, 1, 200};
    static inline Parametro VEL_ANDAR{"Andar", "Velocidade (%)", "and_vel", 50, 1, 100};
    static inline Parametro VEL_MEDIDA_MMS{"Andar", "Velocidade medida (mm/s)", "and_mms", 500, 10, 5000};
    static inline Parametro ATRASO_ARRANCADA_MS{"Andar", "Atraso de arrancada (ms)", "and_atraso", 0, 0, 500};
    // 0 desliga a correção: anda só por tempo, pra comparar com e sem giroscópio.
    static inline Parametro KP_RUMO{"Andar", "Kp do rumo (decimos de % por grau)", "and_kp", 30, 0, 200};

    // MANTER RUMO: segura a direção em que o robô estava na largada (gire o
    // dohyo e ele compensa). Mesmo controle proporcional do giro, com alvo 0 e
    // sem fim: dentro da TOLERANCIA freia, fora dela volta a corrigir. Só para
    // quando tocarem no botão de novo. Parâmetros separados dos do giro porque
    // aqui o robô trabalha quase sempre perto do alvo.
    static inline Parametro RUMO_KP{"Rumo", "Kp (decimos de % por grau)", "rumo_kp", 20, 1, 200};
    static inline Parametro RUMO_VEL_MAX{"Rumo", "Velocidade maxima (%)", "rumo_vmax", 70, 0, 100};
    static inline Parametro RUMO_VEL_MIN{"Rumo", "Velocidade minima (%)", "rumo_vmin", 25, 0, 100};
    static inline Parametro RUMO_TOLERANCIA{"Rumo", "Tolerancia (graus)", "rumo_tol", 2, 0, 45};

    // Giroscópio a cada 500 µs (2000 Hz, o máximo dele).
    static constexpr uint32_t PERIODO_GIRO_US = 500;
    static constexpr unsigned long CALIBRACAO_MS = 2000;
    // Acima disso o robô provavelmente mexeu durante a calibração.
    static constexpr double DESVIO_MAX_CALIBRACAO_DPS = 2.0;

    enum class Fase {
        Esperando, // antes da largada; o primeiro engage() começa a busca
        Rodando,
        Terminado, // freado, parado até reiniciar
    };
    Fase _fase = Fase::Esperando;

    // Depois de frear num teste, continua lendo por este tempo para medir
    // quanto o robô ainda escorregou.
    static constexpr unsigned long ASSENTAR_MS = 500;

    double _zeroZ = 0;       // dps descontados de cada leitura
    double _desvioZ = 0;     // desvio padrão da última calibração, em dps
    double _velDps = 0;      // velocidade de giro na última leitura
    double _anguloGraus = 0; // acumulado desde o começo da busca
    uint32_t _proximaLeituraUs = 0;
    uint32_t _ultimaLeituraUs = 0;
    unsigned long _inicioMs = 0;
    unsigned long _duracaoAndarMs = 0;

    // Fotografia do instante da freada, preenchida pelo terminar().
    double _anguloFreada = 0;
    double _velFreada = 0;
    unsigned long _duracaoMs = 0;
    bool _chegou = false; // o giro entrou na tolerância
    double _erroMax = 0;  // maior desvio do rumo no teste, em graus

    size_t _teste = 0;
    bool _assentando = false;
    bool _interrompido = false;
    unsigned long _freadaMs = 0;

    // Z em dps, com o sinal do IMU_INVERTIDO e sem descontar o zero.
    float lerZBruto();
    void calibrarZero();
    // Na primeira chamada depois da largada zera o ângulo e o relógio. Depois,
    // só devolve true na hora de uma leitura nova (a cada 500 µs), já somada
    // em _anguloGraus.
    bool avancarLeitura();
    void terminar();

    using BuscaFn = void (FuegoAuto::*)();
    BuscaFn _buscaAtual = &FuegoAuto::buscaGiroAngulo;

    void buscaGiroAngulo();
    void buscaAndarDistancia();
    void manterRumo();

  public:
    // Buscas que aparecem no site, na ordem do site. A primeira é a padrão.
    static constexpr OpcaoBuscaFn<BuscaFn> BUSCAS[] = {
        {BUSCA_GIRO_ANGULO, "Giro por Ângulo", &FuegoAuto::buscaGiroAngulo},
        {BUSCA_ANDAR_DISTANCIA, "Andar por Distância", &FuegoAuto::buscaAndarDistancia},
    };

    // Testes do site, na ordem dos botões. O id diz qual resultado mostrar.
    static constexpr OpcaoBuscaFn<BuscaFn> TESTES[] = {
        {BUSCA_GIRO_ANGULO, "Teste Giro", &FuegoAuto::buscaGiroAngulo},
        {BUSCA_ANDAR_DISTANCIA, "Teste Distância", &FuegoAuto::buscaAndarDistancia},
        {BUSCA_MANTER_RUMO, "Teste Rumo", &FuegoAuto::manterRumo},
    };
};
// O main_auto.cpp cria a estratégia por este nome.
using ActiveAuto = FuegoAuto;
