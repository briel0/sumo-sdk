#include "BleConfigServer.hpp"
#include "Config.hpp"
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <string.h>

namespace {

    // Mesmo serviço/characteristic da versão anterior (BTstack) — só trocou o
    // stack por baixo, o protocolo do app não muda.
    constexpr char SERVICE_UUID[] = "0000ff10-0000-1000-8000-00805f9b34fb";
    constexpr char CHARACTERISTIC_UUID[] = "0000ff11-0000-1000-8000-00805f9b34fb";

    // O site manda o lado e a distância como letras. Letra desconhecida cai
    // no neutro: sem lado (toca a tabela da esquerda) e distância média.
    Lado parseLado(char c) {
        if(c == 'E') {
            return Lado::Esquerda;
        }
        if(c == 'D') {
            return Lado::Direita;
        }
        return Lado::Nenhum;
    }

    Distancia parseDistancia(char c) {
        if(c == 'P') {
            return Distancia::Perto;
        }
        if(c == 'L') {
            return Distancia::Longe;
        }
        return Distancia::Medio;
    }

    // Comandos do protocolo — ver a tabela completa na conversa de design
    // (WRITE = 1 byte de comando + payload; READ = resposta do último comando).
    enum BleCommand : uint8_t {
        CMD_GET_PROFILE = 0x01,
        CMD_GET_SENSORS = 0x02,
        CMD_SET_STRATEGY = 0x03,
        CMD_SET_TEST = 0x04,
        CMD_TRIGGER_MACRO = 0x05,
        CMD_SET_WEAPON = 0x06,
        CMD_CYCLE_MOTOR_POLARITY = 0x07,
        CMD_GET_PROFILE_CHUNK = 0x08,
    };

    // Quantos bytes do UI_PROFILE_JSON vão em cada resposta do
    // CMD_GET_PROFILE_CHUNK. Um valor de characteristic não passa de 512
    // bytes, e o perfil de um robô com muitas aberturas passa disso.
    constexpr size_t PROFILE_CHUNK_SIZE = 240;

    enum BleAck : uint8_t {
        ACK_OK = 0x00,
        ACK_ERROR = 0x01,
    };

    // Cópia estável do JSON de sensores no instante do comando. Necessária
    // porque _testReadoutJson é uma String mutável, escrita pelo AutoMode::run()
    // enquanto setValue() copia o buffer pro característic — sem essa cópia,
    // um _testReadoutJson sendo reatribuído no meio do strncpy correria risco de
    // leitura inconsistente.
    char s_sensorSnapshot[512];

    // _testReadoutJson é escrita no loop() principal (AutoMode::run(), a cada
    // ~150ms logo após ler os sensores) e lida aqui em handleWrite() — que
    // roda na task própria do Bluedroid, NÃO na task do loop(). String não é
    // thread-safe: sem essa seção crítica, um GET_SENSORS podia pegar o
    // .c_str() no meio de uma reatribuição e devolver JSON corrompido pro
    // app (só acontecia com o teste de sensor ativo, que é quando essa
    // reatribuição vira frequente — combinava exatamente com o sintoma
    // relatado: erro intermitente só "quando lê junto com o VL").
    portMUX_TYPE s_readoutMux = portMUX_INITIALIZER_UNLOCKED;

} // namespace

// A lib BLE nativa entrega o WRITE via uma classe de callback própria (não
// um ponteiro de função C solto como o BTstack) — guarda um ponteiro pra a
// instância dona e repassa pro método público handleWrite().
class BleConfigServerCallbacks : public BLECharacteristicCallbacks {
  public:
    explicit BleConfigServerCallbacks(BleConfigServer *owner) : _owner(owner) {}

    void onWrite(BLECharacteristic *characteristic) override {
        _owner->handleWrite(characteristic);
    }

  private:
    BleConfigServer *_owner;
};

void BleConfigServer::handleWrite(BLECharacteristic *characteristic) {
    uint8_t *buffer = characteristic->getData();
    size_t bufferSize = characteristic->getLength();

    if(bufferSize == 0) {
        return;
    }

    const uint8_t cmd = buffer[0];
    uint8_t ack = ACK_OK;

    switch(cmd) {
        case CMD_GET_PROFILE:
            // UI_PROFILE_JSON é constexpr em flash — ponteiro direto é seguro,
            // setValue() copia o conteúdo, não guarda o ponteiro.
            characteristic->setValue((uint8_t *)Config::UI_PROFILE_JSON, strlen(Config::UI_PROFILE_JSON));
            return;

        case CMD_GET_PROFILE_CHUNK: {
            // Payload: offset:u16 little-endian. Resposta: total:u16
            // little-endian (tamanho do JSON inteiro) + até PROFILE_CHUNK_SIZE
            // bytes a partir do offset. O app pede de novo, somando o que já
            // recebeu, até juntar `total` bytes. O CMD_GET_PROFILE acima fica
            // só pra app antigo, e corta perfil maior que 512 bytes.
            if(bufferSize < 3) {
                ack = ACK_ERROR;
                break;
            }
            const size_t total = strlen(Config::UI_PROFILE_JSON);
            const size_t offset = min((size_t)(buffer[1] | (buffer[2] << 8)), total);
            const size_t len = min(PROFILE_CHUNK_SIZE, total - offset);

            uint8_t chunk[2 + PROFILE_CHUNK_SIZE];
            chunk[0] = total & 0xff;
            chunk[1] = (total >> 8) & 0xff;
            memcpy(chunk + 2, Config::UI_PROFILE_JSON + offset, len);
            characteristic->setValue(chunk, 2 + len);
            return;
        }

        case CMD_GET_SENSORS:
            portENTER_CRITICAL(&s_readoutMux);
            strncpy(s_sensorSnapshot, _testReadoutJson.c_str(), sizeof(s_sensorSnapshot) - 1);
            s_sensorSnapshot[sizeof(s_sensorSnapshot) - 1] = '\0';
            portEXIT_CRITICAL(&s_readoutMux);
            characteristic->setValue((uint8_t *)s_sensorSnapshot, strlen(s_sensorSnapshot));
            return;

        case CMD_SET_STRATEGY:
            if(bufferSize < 5) {
                ack = ACK_ERROR;
                break;
            }
            _currentAutoStrategy.macro = buffer[1];
            _currentAutoStrategy.lado = parseLado((char)buffer[2]);
            _currentAutoStrategy.busca = buffer[3];
            _currentAutoStrategy.armar = buffer[4] != 0;
            // Byte opcional: app antigo manda só 5 e cai no médio.
            _currentAutoStrategy.distancia = bufferSize >= 6 ? parseDistancia((char)buffer[5]) : Distancia::Medio;
            // Idem: u16 little-endian, em ms. Quem não manda larga sem espera.
            _currentAutoStrategy.atrasoInicialMs = bufferSize >= 8 ? (unsigned int)(buffer[6] | (buffer[7] << 8)) : 0;
            _currentAutoStrategy.isNew = true;
            break;

        case CMD_SET_TEST: {
            if(bufferSize < 3) {
                ack = ACK_ERROR;
                break;
            }
            const bool isMotor = buffer[1] == 1;
            const bool state = buffer[2] == 1;
            if(isMotor) {
                if(_motorTestCallback)
                    _motorTestCallback(state);
            }
            else {
                if(_sensorTestCallback)
                    _sensorTestCallback(state);
            }
            break;
        }

        case CMD_TRIGGER_MACRO: {
            // Payload: numSteps:u8, depois numSteps x (l:i8, r:i8, d:u16 little-endian).
            // Cap de 8 passos casa com o array fixo _macroTestSteps e com o
            // limite que a rota HTTP /test-macro já impunha.
            if(bufferSize < 2) {
                ack = ACK_ERROR;
                break;
            }
            const uint8_t numSteps = buffer[1];
            if(numSteps < 1 || numSteps > 8 || bufferSize < (size_t)(2 + numSteps * 4)) {
                ack = ACK_ERROR;
                break;
            }
            for(uint8_t i = 0; i < numSteps; i++) {
                const uint8_t *step = buffer + 2 + i * 4;
                _macroTestSteps[i].leftSpeed = (int8_t)step[0];
                _macroTestSteps[i].rightSpeed = (int8_t)step[1];
                _macroTestSteps[i].durationMs = (unsigned long)(step[2] | (step[3] << 8));
                _macroTestSteps[i].scalesWithDistance = false;
            }
            if(_macroTestCallback) {
                MotionSequence seq = {_macroTestSteps, numSteps};
                _macroTestCallback(seq);
            }
            break;
        }

        case CMD_SET_WEAPON: {
            if(bufferSize < 2) {
                ack = ACK_ERROR;
                break;
            }
            const bool arm = buffer[1] == 1;
            if(_weaponCallback)
                _weaponCallback(arm);
            break;
        }

        case CMD_CYCLE_MOTOR_POLARITY: {
            // Resposta não é ACK_OK/ACK_ERROR — é o índice novo (0-7) direto,
            // pro app mostrar sem precisar de um segundo round-trip.
            uint8_t newIndex = _motorPolarityCallback ? _motorPolarityCallback() : 0;
            characteristic->setValue(&newIndex, 1);
            return;
        }

        default:
            ack = ACK_ERROR;
    }

    characteristic->setValue(&ack, 1);
}

void BleConfigServer::begin() {
    BLEDevice::init(Config::ROBOT_NAME);

    BLEServer *server = BLEDevice::createServer();
    BLEService *service = server->createService(SERVICE_UUID);

    _characteristic = service->createCharacteristic(CHARACTERISTIC_UUID, BLECharacteristic::PROPERTY_READ |
                                                                             BLECharacteristic::PROPERTY_WRITE);
    _characteristic->setCallbacks(new BleConfigServerCallbacks(this));

    uint8_t initialAck = ACK_OK;
    _characteristic->setValue(&initialAck, 1);

    service->start();

    BLEAdvertising *advertising = server->getAdvertising();
    advertising->addServiceUUID(SERVICE_UUID);
    advertising->setScanResponse(true);
    // Recomendação padrão da lib pra evitar conexão lenta/instável em
    // iPhone e alguns Android — sem isso a primeira conexão às vezes falha.
    advertising->setMinPreferred(0x06);
    advertising->setMinPreferred(0x12);
    advertising->start();

    Serial.printf("[BLE] GATT server ativo, anunciando '%s'\n", Config::ROBOT_NAME);
}

void BleConfigServer::shutdown() {
    // Só para de anunciar (novos pareamentos) — não derruba a conexão ativa.
    // Mesmo raciocínio do ConfigServer HTTP: matar o rádio com uma resposta
    // pendente no meio arrisca estado inconsistente.
    BLEDevice::getAdvertising()->stop();
    Serial.println("[BLE] Parou de anunciar.");
}

void BleConfigServer::update() {
    // A lib processa os callbacks de característica (read/write) na própria
    // task interna do Bluedroid — não precisa de pump manual aqui. Mantido
    // só por simetria de interface com AutoMode, que chama update() todo
    // frame independente do transporte.
}

void BleConfigServer::setTestReadout(const String &json) {
    portENTER_CRITICAL(&s_readoutMux);
    _testReadoutJson = json;
    portEXIT_CRITICAL(&s_readoutMux);
}

bool BleConfigServer::consumePayload(AutoStrategy &outStrategy) {
    if(!_currentAutoStrategy.isNew) {
        return false;
    }
    outStrategy = _currentAutoStrategy;
    _currentAutoStrategy.isNew = false;
    return true;
}
