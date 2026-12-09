/*
    Teste de sensores do Smoker — bancada, saida no monitor serial.

    Env dedicado (smoker_sensores no platformio.ini): sobe SEM WiFi, SEM
    Bluetooth, SEM maquina de estados e SEM motores. Sem VL53L0X aqui — o
    Smoker usa so JS40F (digital, arco frontal), TSSP4038 (digital, receptor
    passivo do IR do adversario) e QRE1113 (linha, analogico) — entao nao ha
    bring-up de I2C, so leitura direta dos pinos.

    Os pinos vem do proprio Config:: (robots/smoker/robot.hpp, o mesmo
    arquivo que o firmware AUTO usa), entao o que este teste valida e o que o
    robo usa em combate — nao uma copia que envelhece sozinha.

        pio run -e smoker_sensores -t upload && pio device monitor -b 115200
*/

#include "JS40F.hpp"
#include "ParametrosNvs.hpp"
#include "QRE1113.hpp"
#include "TSSP4038.hpp"
#include "robot.hpp"
#include <Arduino.h>

static constexpr unsigned long PERIODO_MS = 200;
static constexpr int LINHAS_POR_CABECALHO = 20;

static JS40F sensorEsq(Config::PIN_JS_ESQ);
static JS40F sensorDir(Config::PIN_JS_DIR);
static JS40F sensorFrontal(Config::PIN_JS_FRONT);
static TSSP4038 irEsq(Config::IR_ESQ);
static TSSP4038 irDir(Config::IR_DIR);
static TSSP4038 irFrontal(Config::IR_FRONT);
static QRE1113 linhaEsq(Config::PIN_LINHA_ESQ, Config::LINHA_THRESHOLD_ESQ.referencia());
static QRE1113 linhaDir(Config::PIN_LINHA_DIR, Config::LINHA_THRESHOLD_DIR.referencia());

static int linhasImpressas = 0;

static void imprimirCabecalho() {
    Serial.println();
    Serial.println("   Esq   Dir  Front | IREsq IRDir IRFront |  LinEsq  LinDir");
    Serial.println("  ---------------------------------------------------------");
    linhasImpressas = 0;
}

void setup() {
    // Liga o transistor dos JS40F antes de qualquer outra coisa: quanto mais
    // cedo ele sobe, mais tempo de estabilização o sensor tem até a leitura.
    // Os TSSP4038 não passam por esse transistor.
    pinMode(Config::PIN_SENSOR_POWER, OUTPUT);
    digitalWrite(Config::PIN_SENSOR_POWER, HIGH);

    Serial.begin(115200);
    // Antes de tudo que usa número de ajuste: o que foi salvo pelo site vale
    // mais que o padrão do código.
    ParametrosNvs::carregar();
    delay(500);

    Serial.println();
    Serial.println("=========================================================");
    Serial.println("  TESTE DE SENSORES - SMOKER");
    Serial.println("=========================================================");

    Serial.println("\n-- JS40F (digital, arco frontal) --");
    Serial.printf("  Alimentação pino %d (transistor) -> HIGH\n", Config::PIN_SENSOR_POWER);
    sensorEsq.init();
    sensorDir.init();
    sensorFrontal.init();
    Serial.printf("  Esquerda    pino %d\n", Config::PIN_JS_ESQ);
    Serial.printf("  Direita     pino %d\n", Config::PIN_JS_DIR);
    Serial.printf("  Frontal     pino %d\n", Config::PIN_JS_FRONT);

    Serial.println("\n-- TSSP4038 (digital, receptor passivo 38kHz) --");
    irEsq.init();
    irDir.init();
    irFrontal.init();
    Serial.printf("  Esquerda    pino %d\n", Config::IR_ESQ);
    Serial.printf("  Direita     pino %d\n", Config::IR_DIR);
    Serial.printf("  Frontal     pino %d\n", Config::IR_FRONT);

    Serial.println("\n-- QRE1113 (linha, analogico) --");
    linhaEsq.init();
    linhaDir.init();
    Serial.printf("  Linha Esq   pino %d  threshold %d\n", Config::PIN_LINHA_ESQ, Config::LINHA_THRESHOLD_ESQ.valor());
    Serial.printf("  Linha Dir   pino %d  threshold %d\n", Config::PIN_LINHA_DIR, Config::LINHA_THRESHOLD_DIR.valor());

    Serial.println("\nJS40F: 1 = alvo detectado, 0 = livre. TSSP4038: 1 = IR de 38kHz chegando, 0 = nada.");
    Serial.println("Linha: valor ADC bruto (0-4095).");
    imprimirCabecalho();
}

void loop() {
    static unsigned long ultima = 0;
    unsigned long agora = millis();
    if(agora - ultima < PERIODO_MS) {
        return;
    }
    ultima = agora;

    if(linhasImpressas >= LINHAS_POR_CABECALHO) {
        imprimirCabecalho();
    }

    Serial.printf("    %d     %d     %d  |   %d     %d      %d    |   %4u    %4u\n", sensorEsq.hasTarget() ? 1 : 0,
                  sensorDir.hasTarget() ? 1 : 0, sensorFrontal.hasTarget() ? 1 : 0, irEsq.hasSignal() ? 1 : 0,
                  irDir.hasSignal() ? 1 : 0, irFrontal.hasSignal() ? 1 : 0, linhaEsq.readRaw(), linhaDir.readRaw());

    linhasImpressas++;
}
