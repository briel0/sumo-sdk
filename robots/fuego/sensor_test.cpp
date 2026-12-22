/*
    Teste de sensores do Fuego — bancada, saída no monitor serial.

    Env fuego_sensores no platformio.ini: só o ImuSensor e este arquivo, sem
    motores, sem rádio. O BMI088 é o único sensor do Fuego. Serve também pra
    testar um módulo solto: qualquer ESP32 com ele nos pinos do robot.hpp.

    Ligação (ESP32 <- módulo):
        3V3 <- VCC        GPIO 21 <- SDA       3V3 <- csA
        GND <- GND        GPIO 22 <- SCK       3V3 <- csG
        SDO: no Fuego fica em nivel alto (0x19/0x69, ver robot.hpp).
        INT1..INT4 soltos

    Quatro testes, nesta ordem:

      1. Presença: varredura do I2C e subida dos dois sensores (OK/FALHOU).
      2. Tempo de leitura: quanto uma leitura de cada sensor ocupa o I2C, e se
         a do giroscópio cabe nos 500 µs.
      3. Repouso: 2 s com a placa parada; média e desvio de cada eixo. A média
         do giroscópio é o desvio do zero; a do acelerômetro deve somar ~9,8.
      4. Leitura ao vivo: giroscópio a cada 500 µs, acelerômetro a cada 5 ms,
         uma linha a cada 200 ms, com a taxa que de fato saiu.

        make sensores-fuego    (compila, grava e abre o monitor)
        pio run -e fuego_sensores -t upload && pio device monitor -b 115200
*/

#include "ImuSensor.hpp"
#include "robot.hpp"
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <optional>

namespace {

    static constexpr int PIN_SDA = Config::PIN_IMU_SDA;
    static constexpr int PIN_SCL = Config::PIN_IMU_SCL;
    static constexpr uint32_t I2C_HZ = 400000;

    // Giroscópio a cada 500 µs (2000 Hz, o máximo dele), acelerômetro a cada
    // 5 ms, uma linha no serial a cada 200 ms.
    static constexpr uint32_t PERIODO_GIRO_US = 500;
    static constexpr uint32_t PERIODO_ACCEL_US = 5000;
    static constexpr uint32_t PERIODO_SERIAL_US = 200000;

    static constexpr uint32_t REPOUSO_MS = 2000;
    static constexpr int LINHAS_POR_CABECALHO = 20;

    // Dispara a cada `periodoUs` num compasso fixo, como o intervalo dos VL,
    // mas em micros(). Se o loop chegou tão tarde que já passou da hora da
    // próxima também, aquela amostra se perdeu: conta em `perdidas` e o
    // compasso recomeça de agora, em vez de disparar várias seguidas.
    struct Agenda {
        uint32_t periodoUs;
        uint32_t proximo = 0;
        uint32_t perdidas = 0;

        explicit Agenda(uint32_t periodo) : periodoUs(periodo) {}

        void reiniciar(uint32_t agora) {
            proximo = agora;
            perdidas = 0;
        }

        bool vez(uint32_t agora) {
            if((int32_t)(agora - proximo) < 0) {
                return false;
            }
            proximo += periodoUs;
            if((int32_t)(agora - proximo) >= 0) {
                perdidas++;
                proximo = agora + periodoUs;
            }
            return true;
        }
    };

    // Média e desvio padrão sem guardar as amostras.
    struct Estat {
        double soma = 0;
        double soma2 = 0;
        uint32_t n = 0;

        void add(double x) {
            soma += x;
            soma2 += x * x;
            n++;
        }
        double media() const {
            return n ? soma / n : 0;
        }
        double desvio() const {
            if(n < 2) {
                return 0;
            }
            double m = media();
            double var = soma2 / n - m * m;
            return var > 0 ? sqrt(var) : 0;
        }
    };

    struct Enderecos {
        uint8_t accel = 0; // 0 = não respondeu
        uint8_t gyro = 0;
    };

    // Antes do Serial.begin: com o buffer de 1 KB, imprimir uma linha não
    // trava o loop esperando a UART, o que atrasaria as leituras.
    inline void iniciarSerial() {
        Serial.setTxBufferSize(1024);
        Serial.begin(115200);
        delay(500);
    }

    inline void iniciarI2C() {
        Wire.begin(PIN_SDA, PIN_SCL, I2C_HZ);
    }

    inline bool responde(uint8_t addr) {
        Wire.beginTransmission(addr);
        return Wire.endTransmission() == 0;
    }

    // Lista quem responde no barramento e acha os dois sensores do BMI088.
    // Imprime o diagnóstico do que faltar.
    inline Enderecos varrerI2C() {
        Serial.print("  responderam: ");
        int achados = 0;
        for(uint8_t addr = 1; addr < 127; addr++) {
            if(responde(addr)) {
                Serial.printf("0x%02X ", addr);
                achados++;
            }
        }
        Serial.println(achados ? "" : "(ninguem)");

        Enderecos e;
        if(responde(ImuSensor::ACCEL_ADDR_SDO_GND)) {
            e.accel = ImuSensor::ACCEL_ADDR_SDO_GND;
        }
        else if(responde(ImuSensor::ACCEL_ADDR_SDO_VCC)) {
            e.accel = ImuSensor::ACCEL_ADDR_SDO_VCC;
        }
        if(responde(ImuSensor::GYRO_ADDR_SDO_GND)) {
            e.gyro = ImuSensor::GYRO_ADDR_SDO_GND;
        }
        else if(responde(ImuSensor::GYRO_ADDR_SDO_VCC)) {
            e.gyro = ImuSensor::GYRO_ADDR_SDO_VCC;
        }

        Serial.printf("  (esperado pelo robot.hpp: 0x%02X = acelerometro, 0x%02X = giroscopio)\n", Config::IMU_ACCEL_ADDR,
                      Config::IMU_GYRO_ADDR);
        if(!e.accel && !e.gyro) {
            Serial.println("  !! Nenhum dos dois respondeu. Confira VCC em 3V3, GND,");
            Serial.println("     SDA no 21, SCK no 22 e csA/csG em 3V3.");
        }
        else if(e.accel && !e.gyro) {
            Serial.println("  !! So o acelerometro respondeu: o giroscopio deve estar em");
            Serial.println("     modo SPI (pino PS do chip em GND). O acelerometro sempre");
            Serial.println("     sobe em I2C, o giroscopio depende do PS. Veja os resistores");
            Serial.println("     marcados IIC na placa.");
        }
        else if(!e.accel && e.gyro) {
            Serial.println("  !! So o giroscopio respondeu: confira o csA em 3V3.");
        }
        // O AUTO não varre: usa os endereços do robot.hpp. Se o módulo
        // respondeu em outro, este teste funciona e o AUTO não acha o sensor.
        if((e.accel && e.accel != Config::IMU_ACCEL_ADDR) || (e.gyro && e.gyro != Config::IMU_GYRO_ADDR)) {
            Serial.println("  !! Os enderecos que responderam nao sao os do robot.hpp (IMU_ACCEL_ADDR /");
            Serial.println("     IMU_GYRO_ADDR): o AUTO nao vai achar o sensor. Mude o robot.hpp ou o SDO.");
        }
        return e;
    }

    // Lê com a placa parada por REPOUSO_MS, no mesmo ritmo do teste, e
    // acumula média e desvio de cada eixo. accel = nullptr pula o acelerômetro.
    inline void medirRepouso(ImuSensor &imu, bool comGiro, Estat giro[3], Estat *accel) {
        Agenda agGiro(PERIODO_GIRO_US);
        Agenda agAccel(PERIODO_ACCEL_US);
        uint32_t inicio = micros();
        agGiro.reiniciar(inicio);
        agAccel.reiniciar(inicio);
        while(micros() - inicio < REPOUSO_MS * 1000UL) {
            uint32_t agora = micros();
            if(comGiro && agGiro.vez(agora)) {
                imu.readGyro();
                giro[0].add(imu.gyroX_dps());
                giro[1].add(imu.gyroY_dps());
                giro[2].add(imu.gyroZ_dps());
            }
            if(accel && agAccel.vez(agora)) {
                imu.readAccel();
                accel[0].add(imu.accelX_mss());
                accel[1].add(imu.accelY_mss());
                accel[2].add(imu.accelZ_mss());
            }
        }
    }

    inline void contagemRegressiva(const char *oQue) {
        Serial.printf("\n  Deixe a placa PARADA: %s em ", oQue);
        for(int i = 3; i > 0; i--) {
            Serial.printf("%d.. ", i);
            delay(1000);
        }
        Serial.println("medindo");
    }

} // namespace

static constexpr int AMOSTRAS_TEMPO_GIRO = 1000;
static constexpr int AMOSTRAS_TEMPO_ACCEL = 200;

// Construído depois da varredura, com os endereços que responderam.
static std::optional<ImuSensor> imu;
static bool okAccel = false;
static bool okGiro = false;

static Agenda agGiro(PERIODO_GIRO_US);
static Agenda agAccel(PERIODO_ACCEL_US);
static Agenda agSerial(PERIODO_SERIAL_US);

// Janela entre duas linhas impressas.
static uint32_t leiturasJanela = 0;
static uint32_t somaUsJanela = 0;
static uint32_t maxUsJanela = 0;
static uint32_t inicioJanela = 0;
static int linhasImpressas = 0;

static void subir(const char *nome, uint8_t addr, bool (ImuSensor::*init)(), uint8_t (ImuSensor::*lerId)(),
                  uint8_t idEsperado, bool &destino) {
    if(!addr) {
        Serial.printf("  %-13s nao respondeu, pulando\n", nome);
        return;
    }
    Serial.printf("  %-13s 0x%02X ... ", nome, addr);
    destino = ((*imu).*init)();
    if(destino) {
        Serial.println("OK");
    }
    else {
        Serial.printf("FALHOU (ID lido 0x%02X, esperado 0x%02X)\n", ((*imu).*lerId)(), idEsperado);
    }
}

// Mede quanto tempo cada leitura prende o loop.
static void testarTempo() {
    Serial.println("\n-- 2. Tempo de leitura (I2C a 400 kHz) --");
    if(okGiro) {
        uint32_t soma = 0;
        uint32_t maximo = 0;
        for(int i = 0; i < AMOSTRAS_TEMPO_GIRO; i++) {
            uint32_t t0 = micros();
            imu->readGyro();
            uint32_t dt = micros() - t0;
            soma += dt;
            maximo = max(maximo, dt);
        }
        uint32_t media = soma / AMOSTRAS_TEMPO_GIRO;
        Serial.printf("  giroscopio:    media %4u us, max %4u us -> %s nos %u us\n", media, maximo,
                      maximo < PERIODO_GIRO_US ? "cabe" : "NAO cabe", PERIODO_GIRO_US);
        Serial.printf("                 (ocupa %u%% do tempo a 2000 Hz)\n", media * 100 / PERIODO_GIRO_US);
    }
    if(okAccel) {
        uint32_t soma = 0;
        uint32_t maximo = 0;
        for(int i = 0; i < AMOSTRAS_TEMPO_ACCEL; i++) {
            uint32_t t0 = micros();
            imu->readAccel();
            uint32_t dt = micros() - t0;
            soma += dt;
            maximo = max(maximo, dt);
        }
        Serial.printf("  acelerometro:  media %4u us, max %4u us\n", soma / AMOSTRAS_TEMPO_ACCEL, maximo);
    }
}

static void testarRepouso() {
    Serial.println("\n-- 3. Repouso --");
    contagemRegressiva("2 s de leitura");

    Estat giro[3];
    Estat accel[3];
    medirRepouso(*imu, okGiro, giro, okAccel ? accel : nullptr);

    const char *eixos = "XYZ";
    if(okGiro) {
        Serial.printf("  giroscopio (dps), %u amostras:\n", giro[0].n);
        for(int i = 0; i < 3; i++) {
            Serial.printf("    %c  media %+7.3f  desvio %6.3f   (zero desviado = %+6.1f graus/min)\n", eixos[i],
                          giro[i].media(), giro[i].desvio(), giro[i].media() * 60);
        }
    }
    if(okAccel) {
        Serial.printf("  acelerometro (m/s2), %u amostras:\n", accel[0].n);
        for(int i = 0; i < 3; i++) {
            Serial.printf("    %c  media %+7.3f  desvio %6.3f\n", eixos[i], accel[i].media(), accel[i].desvio());
        }
        double modulo = sqrt(accel[0].media() * accel[0].media() + accel[1].media() * accel[1].media() +
                             accel[2].media() * accel[2].media());
        Serial.printf("    |a| = %.2f m/s2 (esperado ~9.81, so a gravidade)\n", modulo);
    }
}

static void imprimirCabecalho() {
    Serial.println();
    Serial.println("      gx      gy      gz |      ax      ay      az |  giro  leit med/max  perdidas");
    Serial.println("   (dps)                 |  (m/s2)                |  (Hz)      (us)");
    Serial.println("  -------------------------------------------------------------------------------");
    linhasImpressas = 0;
}

static void imprimirLinha(uint32_t agora) {
    if(linhasImpressas >= LINHAS_POR_CABECALHO) {
        imprimirCabecalho();
    }

    if(okGiro) {
        Serial.printf(" %+7.1f %+7.1f %+7.1f |", imu->gyroX_dps(), imu->gyroY_dps(), imu->gyroZ_dps());
    }
    else {
        Serial.print("     off     off     off |");
    }
    if(okAccel) {
        Serial.printf(" %+7.2f %+7.2f %+7.2f |", imu->accelX_mss(), imu->accelY_mss(), imu->accelZ_mss());
    }
    else {
        Serial.print("     off     off     off |");
    }

    uint32_t janelaUs = agora - inicioJanela;
    uint32_t hz = janelaUs ? (uint32_t)((uint64_t)leiturasJanela * 1000000ULL / janelaUs) : 0;
    uint32_t mediaUs = leiturasJanela ? somaUsJanela / leiturasJanela : 0;
    Serial.printf("  %4u   %4u/%-4u   %6u\n", hz, mediaUs, maxUsJanela, agGiro.perdidas);

    linhasImpressas++;
    leiturasJanela = 0;
    somaUsJanela = 0;
    maxUsJanela = 0;
    inicioJanela = agora;
}

void setup() {
    iniciarSerial();

    Serial.println();
    Serial.println("=========================================================");
    Serial.println("  TESTE DE LEITURA - BMI088 (I2C)");
    Serial.println("=========================================================");

    iniciarI2C();
    Serial.println("\n-- 1. Presenca --");
    Enderecos e = varrerI2C();

    imu.emplace(e.accel ? e.accel : Config::IMU_ACCEL_ADDR, e.gyro ? e.gyro : Config::IMU_GYRO_ADDR);
    Serial.println();
    subir("acelerometro", e.accel, &ImuSensor::initAccel, &ImuSensor::accelChipId, ImuSensor::ACCEL_CHIP_ID, okAccel);
    subir("giroscopio", e.gyro, &ImuSensor::initGyro, &ImuSensor::gyroChipId, ImuSensor::GYRO_CHIP_ID, okGiro);

    if(!okAccel && !okGiro) {
        Serial.println("\nNenhum sensor subiu. Corrija a ligacao e aperte o EN da placa.");
        return;
    }

    testarTempo();
    testarRepouso();

    Serial.println("\n-- 4. Ao vivo --");
    Serial.println("  giro = leituras/s que sairam; perdidas = amostras do giroscopio que o");
    Serial.println("  loop nao alcancou (acumulado; deve ficar parado).");
    imprimirCabecalho();

    uint32_t agora = micros();
    agGiro.reiniciar(agora);
    agAccel.reiniciar(agora);
    agSerial.reiniciar(agora + PERIODO_SERIAL_US);
    inicioJanela = agora;
}

void loop() {
    if(!okAccel && !okGiro) {
        return;
    }

    uint32_t agora = micros();

    if(okGiro && agGiro.vez(agora)) {
        uint32_t t0 = micros();
        imu->readGyro();
        uint32_t dt = micros() - t0;
        leiturasJanela++;
        somaUsJanela += dt;
        maxUsJanela = max(maxUsJanela, dt);
    }

    if(okAccel && agAccel.vez(agora)) {
        imu->readAccel();
    }

    if(agSerial.vez(agora)) {
        imprimirLinha(agora);
    }
}
