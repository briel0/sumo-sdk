#pragma once
#include "RobotTypes.hpp"
#include <Arduino.h>

class Drive;
class WeaponSystem;

/**
    @class CombatStrategy
    @brief Interface que define o contrato de combate autônomo.

    O AutoMode não sabe qual robô está lutando — só sabe chamar
    init() uma vez e engage() a cada frame.

    Cada robô com modo autônomo implementa essa interface
    com seus próprios sensores, lógica de busca e ataque. Motores e armas
    chegam no construtor e ficam em _drive e _weapons.
*/
class CombatStrategy {
  public:
    CombatStrategy(Drive &drive, WeaponSystem &weapons) : _drive(drive), _weapons(weapons) {}
    virtual ~CombatStrategy() = default;

    /**
    @brief Inicializa os sensores e estado interno da estratégia.
    Chamado uma única vez pelo AutoMode ao entrar em combate.
    */
    virtual void init() = 0;

    /**
    @brief Recebe o pacote tático que o piloto mandou pelo site.

    Chamado pelo AutoMode assim que a config chega, ainda antes da largada —
    nunca durante o combate. A estratégia guarda o que lhe interessa; o padrão
    é ignorar tudo, então quem não usa config não precisa sobrescrever.

    Não confundir com init(): aquele roda no boot, muito antes de existir config.
    */
    virtual void configure(const AutoStrategy &cfg) {
        (void)cfg;
    }

    /**
    @brief Executa um frame da lógica de combate.
    Chamado repetidamente pelo AutoMode enquanto o robô está lutando.
    */
    virtual void engage() = 0;

    /**
    @brief Retorna o estado atual dos sensores do robô no formato JSON.
    Pode ser sobrescrito por cada robô para expor seus sensores na interface web de debug.
    */
    virtual String getSensorStatusJSON() {
        return "{}";
    }

  protected:
    Drive &_drive;
    WeaponSystem &_weapons;
};