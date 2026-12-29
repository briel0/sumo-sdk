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

    // --- Testes de bancada do site (opcionais) ---------------------------
    // Um robô que tem testes lista os nomes aqui: o site cria um botão para
    // cada um. Rodam com o rádio ligado, antes da estratégia ser enviada, e o
    // BenchPanel chama tudo isto de dentro do loop().

    virtual size_t numTestes() const {
        return 0;
    }
    // Vai como está para o JSON: sem aspas nem barra invertida.
    virtual const char *nomeTeste(size_t i) const {
        (void)i;
        return "";
    }
    // Prepara o teste i. Pode bloquear (calibração), mas não move o robô.
    virtual void iniciarTeste(size_t i) {
        (void)i;
    }
    // Rota desenhada no site: só quem sabe percorrê-la responde true. A rota
    // chega antes do teste, com o robô parado, em até MAX_TRECHOS_ROTA.
    virtual bool aceitaRota() const {
        return false;
    }
    virtual void definirRota(const TrechoRota *trechos, size_t quantos) {
        (void)trechos;
        (void)quantos;
    }
    // Chamada a cada frame enquanto o site lê os sensores, para quem precisa
    // acompanhar um sinal entre uma leitura publicada e a outra.
    virtual void amostrarSensores() {}
    // Um frame do teste. false = acabou.
    virtual bool rodarTeste() {
        return false;
    }
    // Freia no meio do teste. O finalizarTeste() vem em seguida.
    virtual void pararTeste() {}
    // Acrescenta o resultado como pares ["nome","valor"] separados por
    // vírgula. O pacote inteiro tem que caber em 500 bytes.
    virtual void finalizarTeste(String &campos) {
        (void)campos;
    }

  protected:
    Drive &_drive;
    WeaponSystem &_weapons;
};