#include "Config.hpp"
#include "Drive.hpp"
#include "IRreader.hpp"
#include "RCMode.hpp"
#include "StatusLED.hpp"
#include "WeaponSystem.hpp"
#include <Arduino.h>

// Firmware RC — desacoplado do AUTO (ver src/main.cpp) pra tirar o
// Bluepad32/BTstack do binário do AUTO: eram duas stacks Bluetooth
// disputando o mesmo controller quando os dois modos viviam no mesmo
// main.cpp. Comportamento igual ao branch RC que existia lá antes da
// separação — só perdeu a troca por IR em runtime, agora é reflash pra
// trocar de modo.

Drive drive(Config::RIGHT_POS_PIN, Config::RIGHT_NEG_PIN, Config::LEFT_POS_PIN, Config::LEFT_NEG_PIN);
WeaponSystem weapons;
IRReader ir;
StatusLed statusLed;
RCMode rcMode(drive, weapons, statusLed);

void setup() {
    Serial.begin(115200);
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
