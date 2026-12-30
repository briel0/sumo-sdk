#pragma once

#include "MotionPlayer.hpp"
#include "Piloto.hpp"
#include "Receiver.hpp"

class Drive;
class WeaponSystem;
class StatusLed;

/**
    @class RCMode
    @brief Actor responsible for managing all robot logic during manual control.
*/

class RCMode {
  public:
    RCMode(Drive &drive, WeaponSystem &weapons, StatusLed &statusLed)
        : _drive(drive), _weapons(weapons), _statusLed(statusLed) {}

    /**
    @brief Initializes the RC mode and its subsystems.
    */
    void init();

    // Troca a pilotagem padrão pela do robô (ver Piloto.hpp).
    void usarPiloto(Piloto &piloto) {
        _piloto = &piloto;
    }

    /**
    @brief Executes the manual control logic. O LED só pisca quando o combo
    de polaridade dispara (ver handleMotorPolarity()).
    */
    void run();

    /**
    @brief Returns whether the controller is currently connected and recognized.
    */
    bool controllerConnected() const {
        return _receiver.isConnected();
    }

  private:
    Drive &_drive;
    WeaponSystem &_weapons;
    StatusLed &_statusLed;

    Receiver _receiver;
    Piloto *_piloto = nullptr;
    // Triângulo liga e desliga o piloto, pra comparar no chão com a pilotagem
    // padrão.
    bool _pilotoLigado = true;
    MotionPlayer _macroPlayer;

    /**
    @brief Flag to lock the automatic disarm logic, preventing the weapon from retracting.
    */
    bool _autoDisarmLocked = false;

    void handleWeapons(int throttle, int steer);

    void handleMacros();

    // O botão foi apertado agora (borda), lido do Receiver.
    bool pressed(Botao botao) const;

    // Segurar Start por um tempo cicla a config de polaridade dos motores
    // sem precisar do site — ver .cpp.
    void handleMotorPolarity();

    // 0 = Start não está sendo segurado (ou acabou de soltar). Setado no
    // instante em que Start desce, comparado contra millis() pra medir
    // quanto tempo já ficou segurado.
    unsigned long _polarityHoldStart = 0;

    // Falso logo depois de disparar — precisa soltar Start pra rearmar, senão
    // continuar segurando além do tempo dispararia cyclePolarity() todo
    // frame.
    bool _polarityArmed = true;
};