#pragma once
#include "CombatStrategy.hpp"
#include "ImuSensor.hpp"
#include "Parametros.hpp"
#include "QRE1113.hpp"
#include "RobotTypes.hpp"

// Ids de busca que chegam do site (AutoStrategy::busca).
enum Busca : int {
    BUSCA_GIRO_ANGULO = 1,
    BUSCA_ANDAR_DISTANCIA = 2,
    BUSCA_MANTER_RUMO = 3, // só teste do site, não é busca do AUTO
    BUSCA_LINHA = 4,
    BUSCA_ROTA = 5,  // teste do site; no AUTO a rota é uma abertura (ABERTURA_ROTA)
    TESTE_RAMPA = 6, // só teste do site: a Busca Linha parada, esperando a rampa
};

class FuegoAuto : public CombatStrategy {
  public:
    FuegoAuto(Drive &drive, WeaponSystem &weapons);
    void init() override;
    // Além da busca, calibra o zero do giroscópio: 2 s com o robô PARADO.
    void configure(const AutoStrategy &cfg) override;
    void engage() override;
    String getSensorStatusJSON() override;
    void amostrarSensores() override;
    bool aceitaRota() const override {
        return true;
    }
    void definirRota(const TrechoRota *trechos, size_t quantos) override;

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

    // Distância ESTIMADA pelo acelerômetro, só pra comparar com a régua no
    // Teste Distância: não controla nada. Inclinação e vibração viram erro que
    // cresce com o quadrado do tempo.
    bool _accelOk = false;
    static constexpr uint32_t PERIODO_ACCEL_US = 2500; // 400 Hz, a taxa dele
    double _zeroAx = 0, _zeroAy = 0;                   // m/s² em repouso
    double _vx = 0, _vy = 0;                           // m/s
    double _x = 0, _y = 0;                             // m
    uint32_t _ultimoAccelUs = 0;
    uint32_t _inicioAccelUs = 0;
    void integrarAccel(uint32_t agora);
    double distanciaAccelCm();

    // GIRO POR ÂNGULO: gira no próprio eixo até ANGULO_ALVO e para. Controle
    // proporcional: velocidade = KP x o que falta, entre VEL_MIN e VEL_MAX. Se
    // passar do ponto, o erro troca de sinal e ele volta. Entrou na
    // TOLERANCIA, ou passou do TEMPO_MAX, freia e fica parado até reiniciar.
    // Ângulo positivo = anti-horário visto de cima.
    static inline Parametro ANGULO_ALVO{"Giro", "Angulo alvo (graus)", "giro_alvo", 90, -1080, 1080};
    // O KD desconta do comando a velocidade de giro: quanto mais rápido, mais
    // cedo freia, invertendo os motores se a conta mudar de sinal. 0 desliga.
    // Em décimos de % de motor por grau que falta: 12 = 1,2%/grau.
    static inline Parametro KP{"Giro", "Kp (decimos de % por grau)", "giro_kp", 12, 1, 200};
    // Em milésimos de % por grau/s: 60 = 6% a menos a cada 100 graus/s.
    static inline Parametro KD{"Giro", "Kd (milesimos de % por grau/s)", "giro_kd", 175, 0, 500};
    static inline Parametro VEL_MAX{"Giro", "Velocidade maxima (%)", "giro_vmax", 100, 0, 100};
    // Piso: abaixo disso o robô não sai do lugar. Depende do motor e do dohyo.
    static inline Parametro VEL_MIN{"Giro", "Velocidade minima (%)", "giro_vmin", 30, 0, 100};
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

    // BUSCA LINHA (da Busca Linha do g06rossi/fuego, em cm e graus): anda reto
    // até um QRE ver a borda, dá ré e gira pro lado oposto ao sensor que viu
    // PRIMEIRO. A ré conta a partir de quando os dois saem do branco (no máximo
    // RECUO_MAX_MS esperando). Se o outro também viu (chegou de frente), gira
    // LINHA_GIRO_DOIS. Só quando os dois veem no mesmo instante, ou na queda, o
    // lado alterna, começando pelo escolhido no site; e se isso acontece logo
    // depois de um giro, repete o lado em vez de desfazer o giro.
    // A ré usa a calibração do grupo "Andar" (velocidade, mm/s e atraso); o
    // giro usa a do grupo "Giro". Não termina sozinha.
    static inline Parametro LINHA_VEL_CRUZEIRO{"Busca Linha", "Velocidade do cruzeiro (%)", "bl_vel", 47, 0, 100};
    static inline Parametro LINHA_RECUO_CM{"Busca Linha", "Re na linha (cm)", "bl_re", 7, 1, 50};
    static inline Parametro LINHA_GIRO_GRAUS{"Busca Linha", "Giro na linha (graus)", "bl_giro", 120, 0, 360};
    static inline Parametro LINHA_GIRO_DOIS{"Busca Linha", "Giro vendo os dois (graus)", "bl_giro2", 150, 0, 360};
    static constexpr unsigned long RECUO_MAX_MS = 600;
    static constexpr unsigned long REPETIU_MS = 500;

    // QUEDA na Busca Linha: se a frente abaixou mais que QUEDA_GRAUS em
    // relação a qualquer ponto dos últimos 200 ms, faz a mesma ré e giro da
    // linha. A janela esquece o passado, então o erro acumulado do giroscópio
    // não importa e não há o que recalibrar. O eixo e o sinal dependem de como
    // o módulo está montado.
    static inline Parametro QUEDA_GRAUS{"Queda", "Frente abaixou (graus, 0 desliga)", "q_graus", 4, 0, 45};
    static inline Parametro QUEDA_EIXO{"Queda", "Eixo da inclinacao (0 = X, 1 = Y)", "q_eixo", 0, 0, 1};
    static inline Parametro QUEDA_INVERTIDA{"Queda", "Inverter o sinal (0 ou 1)", "q_inv", 0, 0, 1};

    // RAMPA na Busca Linha e na rota de abertura: se a frente SUBIU mais que
    // RAMPA_GRAUS na mesma janela da queda (o adversário entrou por baixo),
    // roda a macro de dois passos: RAMPA_VEL por RAMPA_MS (a ré) e depois
    // AVANCO_VEL por AVANCO_MS (a nova investida), segurando o rumo. PWM
    // negativo = ré. Usa o eixo e o sinal da queda. Linha branca vence e
    // interrompe a macro: ré e giro.
    static inline Parametro RAMPA_GRAUS{"Rampa", "Frente subiu (graus, 0 desliga)", "r_graus", 4, 0, 45};
    static inline Parametro RAMPA_VEL{"Rampa", "Re: PWM (%, negativo = re)", "r_vel", -100, -100, 100};
    static inline Parametro RAMPA_MS{"Rampa", "Re: tempo (ms)", "r_ms", 300, 50, 3000};
    static inline Parametro AVANCO_VEL{"Rampa", "Avanco: PWM (%, negativo = re)", "r_av_vel", 100, -100, 100};
    static inline Parametro AVANCO_MS{"Rampa", "Avanco: tempo (ms, 0 desliga)", "r_av_ms", 400, 0, 3000};

    static constexpr unsigned long QUEDA_AMOSTRA_MS = 5;
    static constexpr int QUEDA_AMOSTRAS = 40; // 40 x 5 ms = 200 ms
    double _zeroX = 0, _zeroY = 0;            // dps parado
    double _inclinacao = 0;                   // graus, positivo = frente abaixando
    float _janela[QUEDA_AMOSTRAS] = {};
    int _janelaPos = 0;
    unsigned long _janelaMs = 0;
    int _quedas = 0;
    int _rampas = 0;
    double _baseRampa = 0;    // _inclinacao antes de a frente subir
    double _maiorSubida = 0;  // para o resultado do teste, em graus
    // Os testes Queda e Rampa são a Busca Linha parada no cruzeiro, cada um só
    // com o que está testando: o de queda ignora os QRE e a rampa; o de rampa
    // ignora a queda (baixar a frente de volta não pode dar ré).
    bool _semCruzeiro = false;
    bool _ignorarLinha = false;
    bool _ignorarQueda = false;
    bool _ignorarRampa = false;
    void zerarJanela();
    // Quanto a frente abaixou e quanto subiu, em graus, em relação à janela.
    // São os números que se comparam com QUEDA_GRAUS e RAMPA_GRAUS.
    struct Variacao {
        double queda;
        double subida;
    };
    Variacao variacao(unsigned long agora);
    // Soma a última leitura do giroscópio em _inclinacao.
    void integrarInclinacao(double dt);

    // Leitura de sensores: maior queda de cada décimo do último segundo.
    static constexpr int PICOS = 10;
    float _picos[PICOS] = {};
    float _picosSubida[PICOS] = {};
    unsigned long _picoDecimo = 0;
    uint32_t _amostraUs = 0;

    QRE1113 _linhaEsq;
    QRE1113 _linhaDir;
    // Lado do próximo giro com os dois sensores na linha. Começa no escolhido
    // no site e inverte a cada uso.
    bool _ladoSiteDireito = false;
    bool _proximoDireito = false;

    enum class Passo {
        Cruzeiro,
        Recuo,
        Giro,
        Rampa,
    };
    Passo _passo = Passo::Cruzeiro;
    bool _viuEsq = false;
    bool _viuDir = false;
    int _primeiro = 0;           // quem viu primeiro: -1 esq, 1 dir, 0 juntos ou queda
    bool _ultimoDireito = false; // lado do último giro
    bool _repetiu = false;       // a detecção veio logo depois de um giro
    unsigned long _recuoMs = 0;  // quando a ré começou
    unsigned long _fimGiroMs = 0; // 0 = ainda não girou
    double _rumoAlvo = 0;          // ângulo que a reta segura / o giro busca
    unsigned long _passoMs = 0;    // começo do passo atual
    int _batidas = 0;

    // Tempo pra andar a distância, pela calibração do grupo "Andar".
    static unsigned long msParaAndar(int cm);
    // Reta a `vel` (negativa = ré) segurando o _rumoAlvo.
    void andarNoRumo(int vel);
    // Um passo do controle do giro até `alvo` (mesmo ângulo de _anguloGraus).
    void comandarGiro(double alvo);

    // ROTA desenhada no site: para cada trecho, gira até o rumo, assenta, anda
    // a distância (ré se negativa) e assenta de novo. Usa o grupo "Giro" e o
    // grupo "Andar". Linha ou queda andando pra frente abandonam a rota; de ré
    // não há proteção, porque os sensores são da frente.
    static inline Parametro ROTA_PAUSA_MS{"Rota", "Pausa apos girar e andar (ms)", "rota_pausa", 100, 0, 1000};
    enum class PassoRota {
        Comecar,
        Girar,
        Assentar,
        Andar,
        Parar,
    };
    TrechoRota _rota[MAX_TRECHOS_ROTA] = {};
    size_t _numTrechos = 0;
    size_t _trecho = 0;
    PassoRota _passoRota = PassoRota::Comecar;
    const char *_fimRota = "";
    // Abertura do combate pela rota: quando ela acaba (ou é abandonada), a
    // busca escolhida no site assume.
    bool _abrirComRota = false;
    // Um passo do percurso. true = acabou, com o motivo em _fimRota.
    bool percorrerRota();
    void abrirComRota();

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
    void buscaLinha();
    void executarRota();

  public:
    // Buscas que aparecem no site, na ordem do site. A primeira é a padrão.
    static constexpr OpcaoBuscaFn<BuscaFn> BUSCAS[] = {
        {BUSCA_GIRO_ANGULO, "Giro por Ângulo", &FuegoAuto::buscaGiroAngulo},
        {BUSCA_ANDAR_DISTANCIA, "Andar por Distância", &FuegoAuto::buscaAndarDistancia},
        {BUSCA_LINHA, "Busca Linha", &FuegoAuto::buscaLinha},
    };

    // Testes do site, na ordem dos botões. O id diz qual resultado mostrar.
    static constexpr OpcaoBuscaFn<BuscaFn> TESTES[] = {
        {BUSCA_GIRO_ANGULO, "Teste Giro", &FuegoAuto::buscaGiroAngulo},
        {BUSCA_ANDAR_DISTANCIA, "Teste Distância", &FuegoAuto::buscaAndarDistancia},
        {BUSCA_MANTER_RUMO, "Teste Rumo", &FuegoAuto::manterRumo},
        {BUSCA_LINHA, "Teste Queda", &FuegoAuto::buscaLinha},
        {TESTE_RAMPA, "Teste Rampa", &FuegoAuto::buscaLinha},
        {BUSCA_ROTA, "Teste Rota", &FuegoAuto::executarRota},
    };
};
// O main_auto.cpp cria a estratégia por este nome.
using ActiveAuto = FuegoAuto;
