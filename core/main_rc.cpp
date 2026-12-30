#include "Config.hpp"
#include "Drive.hpp"
#include "IRreader.hpp"
#include "ParametrosNvs.hpp"
#include "RCMode.hpp"
#include "StatusLED.hpp"
#include "WeaponSystem.hpp"
#include <Arduino.h>
// Robô com pilotagem própria tem um rc_piloto.hpp na pasta dele (Piloto.hpp).
#if __has_include("rc_piloto.hpp")
#include "rc_piloto.hpp"
#define TEM_PILOTO
#endif

// Firmware RC. O AUTO é outro firmware (core/main_auto.cpp); o porquê está em
// docs/decisoes.md.

Drive drive(Config::RIGHT_POS_PIN, Config::RIGHT_NEG_PIN, Config::LEFT_POS_PIN, Config::LEFT_NEG_PIN);
WeaponSystem weapons;
IRReader ir;
StatusLed statusLed;
RCMode rcMode(drive, weapons, statusLed);
#ifdef TEM_PILOTO
ActivePiloto piloto;
#endif

void setup() {
    Serial.begin(115200);
    // Antes de tudo que usa número de ajuste: o que foi salvo pelo site vale
    // mais que o padrão do código.
    ParametrosNvs::carregar();
    Serial.println("[MAIN] Inicializando subsistemas do Sumô (firmware RC).");

    drive.initPolarity();
    Serial.printf("[MAIN] Polaridade dos motores: config #%u\n", drive.currentPolarity());
    statusLed.init(LED_BUILTIN, Config::PIN_STATUS_LED, Config::STATUS_LED_COUNT);
    delay(500);

    ir.init(IR_PIN);
    statusLed.confirmStep();

    for(int i = 0; i < Config::NUM_SERVOS; i++) {
        weapons.addServo(Config::SERVOS[i]);
    }
    weapons.init();
    statusLed.confirmStep();

#ifdef TEM_PILOTO
    // Antes do Bluetooth: calibra com o robô parado.
    piloto.init();
    rcMode.usarPiloto(piloto);
#endif

    rcMode.init();
    ir.shutdown();
    Serial.println("[MAIN] Modo RC engatilhado.");

    statusLed.confirmStep();
    statusLed.confirmStep();
    statusLed.confirmStep();
}

void loop() {
    ir.update();

    if(ir.stop()) {
        drive.setSpeed(0, 0);
        Serial.println("[MAIN] COMANDO DE PARAGEM (3). Reiniciando o sistema...");
        delay(50);
        ESP.restart();
    }

    if(!rcMode.controllerConnected()) {
        statusLed.pairingWave();
    }
    else {
        statusLed.setAll(CRGB::Green); // limpa o laranja residual
    }
    rcMode.run();

    yield();
}
