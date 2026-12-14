#pragma once
#include "CombatStrategy.hpp"
#include "MotionPlayer.hpp"
#include "Parametros.hpp"
#include "RobotTypes.hpp"
#include "hardware/sensors/LDR.hpp"
#include "hardware/sensors/QRE1113.hpp"

// Ids de busca que chegam do site — aqui reaproveitados como escolha do
// delay pra abrir a asa (unica config do Marola).
enum Busca : int {
    ASA_DELAY_100 = 1,
    ASA_DELAY_500 = 2,
    ASA_DELAY_100_GIRO = 3,
    BUSCA_LINHA = 4,
    BUSCA_LINHA_FRENTAO = 5,
};

class MarolaAuto : public CombatStrategy {
  public:
    // Buscas que aparecem no site, na ordem do site: o id (do enum acima) e o
    // nome. Aqui cada id e so configuracao (nao uma funcao de busca), entao a
    // tabela nao aponta pra funcao: para adicionar uma, crie o id no enum,
    // trate ele no configure() do auto.cpp e acrescente uma linha aqui.
    static constexpr OpcaoBusca BUSCAS[] = {
        {ASA_DELAY_100, "Asa 100 ms"},
        {ASA_DELAY_500, "Asa 500 ms"},
        {ASA_DELAY_100_GIRO, "Asa 100 ms + Giro"},
        {BUSCA_LINHA, "Busca Sensor de Linha"},
        {BUSCA_LINHA_FRENTAO, "Busca Sensor de Linha + Frentão"},
    };

    MarolaAuto(Drive &drive, WeaponSystem &weapons);
    void init() override;
    void configure(const AutoStrategy &cfg) override;
    void engage() override;
    String getSensorStatusJSON() override;

  private:
    LDR _ldrEsq;
    LDR _ldrDir;
    LDR _ldrFrente;
    QRE1113 _linhaEsq;
    QRE1113 _linhaDir;

    // Toca o giro inicial e as fugas de borda. E o unico dono dos motores
    // enquanto estiver ativo.
    MotionPlayer _player;

    unsigned long _atrasoAbrirAsaMs = 100;
    unsigned long _tempoEntradaCombate = 0;

    // 100ms: anda durante a espera. 500ms: bloqueante — fica parado até a
    // asa abrir e só então sai andando (ver engage()).
    bool _bloqueiaAteAbrir = false;

    // ASA_DELAY_100_GIRO: aponta pra MACRO_GIRO_INICIAL_ESQUERDA/DIREITA (Config.hpp)
    // conforme cfg.lado — nullptr fora desse modo. Tocada uma vez ao
    // entrar em combate, antes do avanço reto — ver engage().
    const MotionSequence *_giroInicialMacro = nullptr;

    // Auto simplificado: anda pra frente até o STOP do IR (botão 3, ver
    // main_auto.cpp) — sem lógica de busca, fora a espera pra abrir a asa e a fuga
    // de borda pelos QRE1113 (MACRO_FUGA_LINHA_*, via _player). Os LDRs
    // continuam lidos só pro getSensorStatusJSON().
    static inline Parametro VEL_ATAQUE_MAX{"Ataque", "Avanco no combate (%)", "vel_ataque", 100, 0, 100};

    // BUSCA_LINHA: avanca devagar o tempo todo, deixando a fuga de borda
    // decidir pra onde ir. A asa abre igual ao ASA_DELAY_100.
    static inline Parametro VEL_BUSCA_LINHA{"Busca", "Avanco da busca de linha (%)", "vel_linha", 55, 0, 100};

    // Velocidade do avanco reto, escolhida no configure() conforme a busca.
    int _velAvanco = VEL_ATAQUE_MAX;

    // BUSCA_LINHA_FRENTAO: igual a BUSCA_LINHA, mas passado esse tempo desde a
    // entrada em combate o avanco sobe pra VEL_ATAQUE_MAX. A fuga de borda
    // continua valendo depois disso.
    static inline Parametro FRENTAO_APOS_MS{"Busca", "Frentao depois de (ms)", "frentao_ms", 3000, 0, 20000};

    // Liga o comportamento acima; so a BUSCA_LINHA_FRENTAO deixa em true.
    bool _frentaoAposTempo = false;
};

// O main_auto.cpp cria a estratégia por este nome.
using ActiveAuto = MarolaAuto;
