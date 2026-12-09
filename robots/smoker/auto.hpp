#pragma once
#include "CombatStrategy.hpp"
#include "JS40F.hpp"
#include "MotionPlayer.hpp"
#include "Parametros.hpp"
#include "QRE1113.hpp"
#include "RobotTypes.hpp"
#include "TSSP4038.hpp"

// Ids de busca que chegam do site (AutoStrategy::busca).
enum Busca : int {
    BUSCA_PADRAO = 1,
    BUSCA_IR = 2,
    BUSCA_PINBALL = 3,
};

// Buscas que aparecem no site, na ordem do site: o id (do enum acima) e o
// nome. Para adicionar uma, crie o id no enum, trate ele no configure() do
// auto.cpp e acrescente uma linha aqui.
static constexpr OpcaoBusca BUSCAS[] = {
    {BUSCA_PADRAO, "Busca Padrão"},
    {BUSCA_IR, "Busca IR"},
    {BUSCA_PINBALL, "Busca Pinball"},
};

class SmokerAuto : public CombatStrategy {
  public:
    SmokerAuto(Drive &drive, WeaponSystem &weapons);
    void init() override;
    void configure(const AutoStrategy &cfg) override;
    void engage() override;
    String getSensorStatusJSON() override;

  private:
    // Arco frontal: tres JS40F digitais.
    JS40F _sensorEsq;
    JS40F _sensorDir;
    JS40F _sensorFrontal;

    // Receptores passivos: enxergam o IR que o sensor do adversario emite.
    // So entram na decisao na BUSCA IR; na PADRAO ficam so pro
    // getSensorStatusJSON().
    TSSP4038 _irEsq;
    TSSP4038 _irDir;
    TSSP4038 _irFrontal;

    // Borda do dojo: dois QRE1113 analogicos, um por lado da frente.
    QRE1113 _linhaEsq;
    QRE1113 _linhaDir;

    // Toca as fugas de borda. E o unico dono dos motores enquanto estiver
    // ativo, inclusive por cima da busca escolhida no site.
    MotionPlayer _player;

    Direction _ultimoLado = Direction::Left;

    // BUSCA IR: mesma logica da PADRAO, mas quem decide sao os tres TSSP4038
    // no lugar dos JS40F, e o transistor do PIN_SENSOR_POWER fica desligado. O
    // configure() resolve isso uma unica vez, antes da largada.
    bool _buscaIr = false;

    // BUSCA PINBALL: usa os JS40F como a PADRAO; so troca a rotina de busca.
    bool _pinball = false;

    // Nao arma nada aqui: quem abre a arma e o AutoMode na largada, conforme
    // a config do site. Decide busca/ataque frame a frame, igual a
    // BUSCA PADRAO do ArruelaAuto (mesma logica, so troca ToF/JS40F esq-dir
    // pelos 3 JS40F). ATAQUE: frontal viu alguem, avanca no talo sem girar.
    // BUSCA: lateral viu alguem, gira pra la; cego nos tres, gira pro ultimo
    // lado que viu alguem.
    static inline Parametro VEL_BUSCA_GIRO{"Busca", "Giro da busca (%)", "vel_giro", 80, 0, 100};
    static inline Parametro VEL_ATAQUE_MAX{"Ataque", "Ataque (%)", "vel_ataque", 100, 0, 100};

    void busca(bool viuEsq, bool viuDir);
    void buscaPinball(bool viuEsq, bool viuDir);
    void ataque();
};

// O main_auto.cpp cria a estratégia por este nome.
using ActiveAuto = SmokerAuto;
