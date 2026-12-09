#include "AutoMode.hpp"
#include "Config.hpp"
#include "Drive.hpp"
#include "IRreader.hpp"
#include "ParametrosNvs.hpp"
#include "StatusLED.hpp"
#include "WeaponSystem.hpp"
#include "auto.hpp"
#include <Arduino.h>
#include <Wire.h>

// Firmware AUTO. O RC é outro firmware (core/main_rc.cpp);
// o porquê está em docs/decisoes.md.

Drive drive(Config::RIGHT_POS_PIN, Config::RIGHT_NEG_PIN, Config::LEFT_POS_PIN, Config::LEFT_NEG_PIN);
WeaponSystem weapons;
IRReader ir;
StatusLed statusLed;
ActiveAuto strategy(drive, weapons);
AutoMode autoMode(drive, weapons, statusLed, strategy);

void setup() {
    // Liga o transistor dos sensores antes de qualquer outra coisa: quanto
    // mais cedo ele sobe, mais tempo de estabilização o sensor tem até o
    // combate — e o teste de sensores do painel já lê eles alimentados antes
    // da luta. -1 no perfil = placa sem esse transistor (Caipora).
    if(Config::PIN_SENSOR_POWER >= 0) {
        pinMode(Config::PIN_SENSOR_POWER, OUTPUT);
        digitalWrite(Config::PIN_SENSOR_POWER, HIGH);
    }

    Serial.begin(115200);
    // Antes de tudo que usa número de ajuste: o que foi salvo pelo site vale
    // mais que o padrão do código.
    ParametrosNvs::carregar();
    Wire.begin(); // Inicializa I2C
    Serial.println("[MAIN] Inicializando subsistemas do Sumô (firmware AUTO).");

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

    autoMode.init();
    Serial.println("[MAIN] Modo AUTO engatilhado.");

    statusLed.confirmStep();
    statusLed.confirmStep();
    statusLed.confirmStep();
}

void loop() {
    ir.update();

    if(ir.stop()) {
        statusLed.blinkDebug(5, 20);
        drive.setSpeed(0, 0);
        Serial.println("[MAIN] COMANDO DE PARAGEM (3). Reiniciando o sistema...");
        delay(50);
        ESP.restart();
    }

    autoMode.run(ir.start(), ir.ready());

    yield();
}
