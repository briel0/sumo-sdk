#pragma once
#include "ImuSensor.hpp"
#include "Piloto.hpp"
#include <Arduino.h>

// Fuego no RC, assistido pelo giroscópio. Ângulo positivo = anti-horário visto
// de cima, como no AUTO.
//   - Gatilho, stick solto: segura o rumo (reto, de frente e de ré).
//   - Gatilho e stick: o stick pede uma velocidade de giro.
//   - Só o stick: gira no próprio eixo, com o controle do Teste Giro.
//   - Nada: freia. Parado, não resiste a quem o vira.
class FuegoPiloto : public Piloto {
  public:
    FuegoPiloto();
    void init() override;
    bool disponivel() const override {
        return _ok;
    }
    void atualizar() override;
    void dirigir(Drive &drive, int velocidade, int stick) override;
    void soltar() override;

  private:
    enum class Modo {
        Solto,
        GiroParado,
        Andando,
    };

    static constexpr unsigned long CALIBRACAO_MS = 2000;
    static constexpr int CALIBRACAO_TENTATIVAS = 3;
    // 400 Hz. Cada leitura ocupa ~0,5 ms de I2C: no ritmo do AUTO (2000 Hz) os
    // pacotes do controle caíam de dezenas para 1 por segundo.
    static constexpr uint32_t PERIODO_GIRO_US = 2500;
    // Acima disso o robô provavelmente mexeu durante a calibração.
    static constexpr double DESVIO_MAX_DPS = 2.0;
    // Quanto o rumo pedido pode ficar à frente (ou atrás) do medido. Sem o
    // limite, pedir mais do que o motor dá acumularia giro para pagar depois.
    static constexpr double ERRO_MAX_GRAUS = 45;
    // Ao soltar o stick andando, o rumo só trava quando o giro cai abaixo
    // disso (ou passado o tempo): travar antes faria o robô voltar.
    static constexpr double TRAVA_DPS = 40;
    static constexpr unsigned long TRAVA_MAX_MS = 300;
    // Quanto a potência pode subir por segundo: de 0 a 100% em 125 ms. Subir
    // de uma vez derruba a tensão e reinicia a placa (brownout). Frear e
    // baixar é na hora.
    static constexpr double RAMPA_PCT_POR_S = 800;
    static constexpr unsigned long LOG_MS = 250;

    ImuSensor _imu;
    bool _ok = false;
    double _zeroZ = 0;    // dps descontados de cada leitura
    double _velDps = 0;   // velocidade de giro na última leitura
    double _angulo = 0;   // graus acumulados desde o boot
    double _alvo = 0;     // rumo pedido
    double _dt = 0;       // segundos desde o último dirigir()
    uint32_t _leituraUs = 0;
    uint32_t _comandoUs = 0;
    Modo _modo = Modo::Solto;
    bool _travando = false;
    unsigned long _soltouMs = 0;
    double _saidaEsq = 0; // o que está indo pros motores, já com a rampa
    double _saidaDir = 0;
    unsigned long _logMs = 0;

    float lerZ();
    void calibrarZero();
    // Avança o rumo pedido e devolve quanto falta, limitado a ERRO_MAX_GRAUS.
    double avancarAlvo(double dps);
    // Manda pros motores, subindo no máximo pela rampa.
    void aplicar(Drive &drive, int esq, int dir);
    void girarParado(Drive &drive, int stick);
    void andar(Drive &drive, int velocidade, int stick);
};
// O main_rc.cpp cria o piloto por este nome.
using ActivePiloto = FuegoPiloto;
