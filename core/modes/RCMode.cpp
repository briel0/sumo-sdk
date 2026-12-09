#include "RCMode.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "StatusLED.hpp"
#include "WeaponSystem.hpp"
#include <Arduino.h>

void RCMode::init() {
    _receiver.init();
}

void RCMode::handleWeapons(int throttle, int steer) {
    if(_receiver.circle()) {
        _autoDisarmLocked = !_autoDisarmLocked;
        Serial.printf("[SUMÔ] Auto-desarme: %s\n", _autoDisarmLocked ? "TRAVADO" : "ATIVO");
    }

    bool playerIsMoving = throttle != 0 || steer != 0;
    bool weaponsArmed = _weapons.isDeployed();
    bool macroRunning = _macroPlayer.isPlaying();
    bool autoDisarmFree = !_autoDisarmLocked;

    if(_receiver.dpadUp() && !weaponsArmed) {
        _weapons.deploy();
    }

    if(_receiver.dpadDown() && weaponsArmed) {
        _weapons.retract();
    }

    if(_receiver.r3()) {
        _weapons.retract();
        weaponsArmed = false;
        Serial.println("[SUMÔ] R3: recolhe a arma");
    }

    if(autoDisarmFree) {
        if(!weaponsArmed && (playerIsMoving || macroRunning)) {
            _weapons.deploy();
        }
    }
}

void RCMode::handleMacros() {
    auto triggerMacro = [&](const MotionSequence &seq) {
        if(!_autoDisarmLocked) {
            _weapons.deploy();
        }
        _macroPlayer.play(seq);
    };

    // CONFIGURE AS MACROS AQUI!!!
    int numMacros = sizeof(Config::TABELA_MACROS_ESQ) / sizeof(Config::TABELA_MACROS_ESQ[0]);

    if(_receiver.square()) {
        if(numMacros > 1)
            triggerMacro(*Config::TABELA_MACROS_ESQ[1]);
    }

    else if(_receiver.triangle()) {
        if(numMacros > 1)
            triggerMacro(*Config::TABELA_MACROS_DIR[1]);
    }

    if(_macroPlayer.isPlaying()) {
        _macroPlayer.update(_drive);
    }
}

// Segurar Start por HOLD_MS avança a polaridade dos motores (0..7, dá a
// volta). Um toque sem querer não basta: precisa segurar de propósito.
void RCMode::handleMotorPolarity() {
    static constexpr unsigned long HOLD_MS = 700;
    // Purple: cor que StatusLed ainda não usa pra mais nada (Red/Orange/
    // Green já têm significado — boot, pareamento, conectado), e mais fácil
    // de distinguir delas a olho do que Blue. Flash sólido e bloqueante —
    // mesmo padrão de confirmStep()/blinkDebug(), aceitável aqui porque é um
    // gesto deliberado de bancada, não o hot path de pilotagem.
    static constexpr int FLASH_MS = 250;

    if(!_receiver.startHeld()) {
        _polarityHoldStart = 0;
        _polarityArmed = true;
        return;
    }

    if(_polarityHoldStart == 0) {
        _polarityHoldStart = millis();
    }

    if(_polarityArmed && millis() - _polarityHoldStart >= HOLD_MS) {
        _polarityArmed = false;
        uint8_t idx = _drive.cyclePolarity();
        Serial.printf("[RC] Start segurado %lums: polaridade -> config #%u\n", HOLD_MS, idx);
        _statusLed.setAll(CRGB::Purple);
        delay(FLASH_MS);
    }
}

void RCMode::run() {
    _receiver.update();
    _weapons.update();

    handleMotorPolarity();

    int throttle = _receiver.rightTrigger() - _receiver.leftTrigger();

    // Só pra saber se o piloto está andando (auto-desarme); quem move é o fim do run().
    if(_receiver.crossHeld()) {
        throttle = 100;
    }

    int steer = _receiver.leftStickX();

    handleWeapons(throttle, steer);

    handleMacros();

    if(_macroPlayer.isPlaying()) {
        return;
    }

    // X é o frentão: no talo, reto, sem passar pelo MAX_THROTTLE.
    if(_receiver.crossHeld()) {
        _drive.setSpeed(100, 100);
        return;
    }

    // Gatilhos andam, stick vira. Parado, o stick gira o robô no lugar.
    const int forward = _receiver.rightTrigger();
    const int reverse = _receiver.leftTrigger();
    if(forward == 0 && reverse == 0) {
        const int pivot = steer * Config::RC_PIVOT_LIMIT_PCT / 100;
        _drive.setSpeed(pivot, -pivot);
        return;
    }

    // Andando, o stick só freia a roda de dentro da curva, sem nunca inverter
    // ela: com throttle ± steer, gatilho leve e stick forte faziam a roda de
    // dentro dar ré e o robô pivotar em vez de curvar (modelo do RC do Briga).
    // Com os dois gatilhos, vale o da frente. Cada roda tem um ajuste por
    // sentido (rc.hpp), para o robô andar reto com motores desiguais.
    int left = 0;
    int right = 0;
    if(forward > 0) {
        const int speed = forward * Config::MAX_THROTTLE / 100;
        left = speed * Config::RC_TRIM_LEFT_FORWARD_PCT / 100;
        right = speed * Config::RC_TRIM_RIGHT_FORWARD_PCT / 100;
    }
    else {
        const int speed = -reverse * Config::MAX_THROTTLE / 100;
        left = speed * Config::RC_TRIM_LEFT_REVERSE_PCT / 100;
        right = speed * Config::RC_TRIM_RIGHT_REVERSE_PCT / 100;
    }
    const int innerPct = 100 - abs(steer) * Config::RC_TURN_ATTENUATION_PCT / 100;
    // Roda de dentro: andando pra frente, a do lado do stick; de ré, a do outro.
    if((steer < 0) == (forward > 0)) {
        left = left * innerPct / 100;
    }
    else {
        right = right * innerPct / 100;
    }
    _drive.setSpeed(left, right);
}
