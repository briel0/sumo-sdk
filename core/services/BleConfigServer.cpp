#include "BleConfigServer.hpp"
#include "Config.hpp"
#include "Parametros.hpp"
#include "ParametrosNvs.hpp"
#include "ProfileJson.hpp"
#include "auto.hpp"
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
        // Parâmetros de ajuste (Parametros.hpp). As chaves vão como texto,
        // não como posição: a ordem da lista pode mudar entre firmwares.
        CMD_GET_PARAMS_CHUNK = 0x09, // offset:u16 -> total:u16 + pedaço do JSON
        CMD_SET_PARAM = 0x0A,        // tam:u8, chave, valor:i32 -> ack (vale na hora, sem salvar)
        CMD_SAVE_PARAMS = 0x0B,      // -> ack (grava na NVS)
        CMD_RESET_PARAM = 0x0C,      // tam:u8, chave -> ack (tam 0 = todos; sem salvar)
        // Testes de bancada do robô (CombatStrategy).
        CMD_ROBOT_TEST = 0x0D,       // iniciar:u8, indice:u8 -> ack
        CMD_GET_TEST_RESULT = 0x0E,  // -> JSON do último resultado
        CMD_SET_ROUTE = 0x0F,        // n:u8, n x (giro:i16, cm:i16) -> ack
    };

    // Quantos bytes do perfil vão em cada resposta do
    // CMD_GET_PROFILE_CHUNK. Um valor de characteristic não passa de 512
    // bytes, e o perfil de um robô com muitas aberturas passa disso.
    constexpr size_t PROFILE_CHUNK_SIZE = 240;

    enum BleAck : uint8_t {
        ACK_OK = 0x00,
        ACK_ERROR = 0x01,
    };

    // Lê a chave (tam:u8 + texto) que começa em buffer[1]. false se o pacote
    // é curto demais ou a chave não cabe.
    bool readKey(const uint8_t *buffer, size_t size, char *key, size_t keySize, size_t &next) {
        if(size < 2) {
            return false;
        }
        const size_t len = buffer[1];
        if(len >= keySize || size < 2 + len) {
            return false;
        }
        memcpy(key, buffer + 2, len);
        key[len] = '\0';
        next = 2 + len;
        return true;
    }

    // Resposta em pedaços para textos maiores que uma characteristic (512
    // bytes): total:u16 little-endian + até PROFILE_CHUNK_SIZE bytes a partir
    // do offset que veio no pedido. O site pede de novo, somando o que já
    // recebeu, até juntar `total`.
    bool sendChunk(BLECharacteristic *characteristic, const uint8_t *buffer, size_t size, const String &text) {
        if(size < 3) {
            return false;
        }
        const size_t total = text.length();
        const size_t offset = min((size_t)(buffer[1] | (buffer[2] << 8)), total);
        const size_t len = min(PROFILE_CHUNK_SIZE, total - offset);

        uint8_t chunk[2 + PROFILE_CHUNK_SIZE];
        chunk[0] = total & 0xff;
        chunk[1] = (total >> 8) & 0xff;
        memcpy(chunk + 2, text.c_str() + offset, len);
        characteristic->setValue(chunk, 2 + len);
        return true;
    }

    // Cópia do JSON de sensores feita dentro da seção crítica abaixo.
    char s_sensorSnapshot[512];

    char s_resultSnapshot[512];

    // _testReadoutJson e _testResultJson são escritas no loop() e lida na task do Bluedroid:
    // String não é thread-safe (ver docs/decisoes.md).
    portMUX_TYPE s_readoutMux = portMUX_INITIALIZER_UNLOCKED;

} // namespace

// A lib BLE entrega o WRITE por uma classe de callback: repassa pro
// handleWrite() da instância dona.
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
            // setValue() copia o conteúdo, não guarda o ponteiro.
            characteristic->setValue((uint8_t *)_profileJson.c_str(), _profileJson.length());
            return;

        case CMD_GET_PROFILE_CHUNK:
            // O CMD_GET_PROFILE acima fica só pra app antigo, e corta perfil
            // maior que 512 bytes.
            if(!sendChunk(characteristic, buffer, bufferSize, _profileJson)) {
                ack = ACK_ERROR;
                break;
            }
            return;

        case CMD_GET_PARAMS_CHUNK:
            // Foto da lista no primeiro pedaço: os pedaços seguintes vêm do
            // mesmo texto, mesmo que um valor mude no meio da leitura.
            if(bufferSize >= 3 && buffer[1] == 0 && buffer[2] == 0) {
                _paramsJson = "";
                montarParametrosJson(_paramsJson);
            }
            if(!sendChunk(characteristic, buffer, bufferSize, _paramsJson)) {
                ack = ACK_ERROR;
                break;
            }
            return;

        case CMD_SET_PARAM: {
            char key[Parametro::TAMANHO_MAX_CHAVE + 1];
            size_t next = 0;
            Parametro *param = nullptr;
            if(readKey(buffer, bufferSize, key, sizeof(key), next) && bufferSize >= next + 4) {
                param = Parametro::buscar(key);
            }
            const int32_t value = param ? (int32_t)(buffer[next] | (buffer[next + 1] << 8) | (buffer[next + 2] << 16) |
                                                    ((uint32_t)buffer[next + 3] << 24))
                                        : 0;
            if(param == nullptr || !param->definir(value)) {
                Serial.printf("[PARAM] Recusado: '%s' = %d.\n", param ? key : "?", (int)value);
                ack = ACK_ERROR;
                break;
            }
            Serial.printf("[PARAM] %s = %d (ainda nao salvo).\n", param->nome(), param->valor());
            break;
        }

        case CMD_SAVE_PARAMS:
            ack = ParametrosNvs::salvar() ? ACK_OK : ACK_ERROR;
            break;

        case CMD_RESET_PARAM: {
            char key[Parametro::TAMANHO_MAX_CHAVE + 1];
            size_t next = 0;
            if(!readKey(buffer, bufferSize, key, sizeof(key), next)) {
                ack = ACK_ERROR;
                break;
            }
            if(key[0] == '\0') {
                for(Parametro *p = Parametro::primeiro(); p != nullptr; p = p->proximo()) {
                    p->restaurarPadrao();
                }
                Serial.println("[PARAM] Todos no padrao (ainda nao salvo).");
                break;
            }
            Parametro *param = Parametro::buscar(key);
            if(param == nullptr) {
                ack = ACK_ERROR;
                break;
            }
            param->restaurarPadrao();
            Serial.printf("[PARAM] %s no padrao (ainda nao salvo).\n", param->nome());
            break;
        }

        case CMD_GET_SENSORS:
            portENTER_CRITICAL(&s_readoutMux);
            strncpy(s_sensorSnapshot, _testReadoutJson.c_str(), sizeof(s_sensorSnapshot) - 1);
            s_sensorSnapshot[sizeof(s_sensorSnapshot) - 1] = '\0';
            portEXIT_CRITICAL(&s_readoutMux);
            characteristic->setValue((uint8_t *)s_sensorSnapshot, strlen(s_sensorSnapshot));
            return;

        case CMD_ROBOT_TEST:
            if(bufferSize < 3 || buffer[2] >= _numTests || !_robotTestCallback) {
                ack = ACK_ERROR;
                break;
            }
            _robotTestCallback(buffer[1] == 1, buffer[2]);
            break;

        case CMD_GET_TEST_RESULT:
            portENTER_CRITICAL(&s_readoutMux);
            strncpy(s_resultSnapshot, _testResultJson.c_str(), sizeof(s_resultSnapshot) - 1);
            s_resultSnapshot[sizeof(s_resultSnapshot) - 1] = '\0';
            portEXIT_CRITICAL(&s_readoutMux);
            characteristic->setValue((uint8_t *)s_resultSnapshot, strlen(s_resultSnapshot));
            return;

        case CMD_SET_ROUTE: {
            const size_t quantos = bufferSize >= 2 ? buffer[1] : 0;
            if(!_routeCallback || quantos < 1 || quantos > MAX_TRECHOS_ROTA || bufferSize < 2 + quantos * 4) {
                ack = ACK_ERROR;
                break;
            }
            TrechoRota trechos[MAX_TRECHOS_ROTA];
            for(size_t i = 0; i < quantos; i++) {
                const uint8_t *t = buffer + 2 + i * 4;
                trechos[i].giro = (int16_t)(t[0] | (t[1] << 8));
                trechos[i].cm = (int16_t)(t[2] | (t[3] << 8));
                if(abs(trechos[i].giro) > 180 || abs(trechos[i].cm) > 200) {
                    ack = ACK_ERROR;
                }
            }
            if(ack == ACK_OK) {
                _routeCallback(trechos, quantos);
            }
            break;
        }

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
    _profileJson = "";
    montarPerfilJson(_profileJson, Config::ROBOT_NAME, Config::ABERTURAS,
                     sizeof(Config::ABERTURAS) / sizeof(Config::ABERTURAS[0]), ActiveAuto::BUSCAS,
                     sizeof(ActiveAuto::BUSCAS) / sizeof(ActiveAuto::BUSCAS[0]), Config::NUM_SERVOS > 0, _testNames,
                     _numTests, _routeCallback != nullptr);
    // O app antigo lê o perfil de uma vez só (CMD_GET_PROFILE), que corta em
    // 512 bytes. O site atual lê em pedaços e não tem esse limite.
    Serial.printf("[BLE] Perfil do site: %u bytes%s\n", (unsigned)_profileJson.length(),
                  _profileJson.length() > 512 ? " (passa de 512: o app antigo corta)" : "");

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

void BleConfigServer::setTestResult(const String &json) {
    portENTER_CRITICAL(&s_readoutMux);
    _testResultJson = json;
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
