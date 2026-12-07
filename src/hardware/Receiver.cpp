#include "Receiver.hpp"
#include <esp_mac.h>

Receiver *Receiver::_instance = nullptr;

Receiver::Receiver() {
    _instance = this;
}

void Receiver::init() {
    // Sempre limpa o cache — garante que o BTstack não tenta reconectar
    // com controles de sessões anteriores antes de você escolher qual aceitar
    BP32.forgetBluetoothKeys();

    _pairingMode = true;

    BP32.setup(&Receiver::onConnected, &Receiver::onDisconnected);
    Serial.println("[Receiver] Bluetooth Stack started. Looking for controllers...");
}

void Receiver::onConnected(ControllerPtr ctl) {
    if(_instance->_pairingMode) {
        _instance->_controller = ctl;
        _instance->_pairingMode = false; // trava — só esse controle agora
        Serial.printf("[Receiver] ✅ Controle aceito. MAC: " MACSTR "\n", MAC2STR(ctl->getProperties().btaddr));
    }
    else {
        Serial.println("[Receiver] ❌ Segundo controle rejeitado.");
        ctl->disconnect();
    }
}

void Receiver::onDisconnected(ControllerPtr ctl) {
    Serial.println("[Receiver] ❌ Controller Disconnected or signal lost!");
    if(_instance) {
        _instance->_controller = nullptr;
    }
}

void Receiver::update() {
    BP32.update();

    if(_controller && _controller->isConnected()) {
        updateAxes();
        updateButtons();
    }
    else {
        applyFailsafe();
    }

    /*
    // Opcional: Descomente para debugar os eixos na serial
    static unsigned long lastPrint = 0;
    if(millis() - lastPrint > 2000) {
        Serial.printf("LX: %d | LT: %d | RT: %d\n", _leftStickX, _leftTrigger, _rightTrigger);
        lastPrint = millis();
    }
    */
}

void Receiver::updateAxes() {
    int rawLT = _controller->brake();
    int rawRT = _controller->throttle();
    int rawLX = _controller->axisX();

    // Mapeamento idêntico à versão mais recente (compatível com os getters do RCMode)
    _leftTrigger = (rawLT < TRIGGER_DEADZONE) ? 0 : (rawLT * 100) / 1023;
    _rightTrigger = (rawRT < TRIGGER_DEADZONE) ? 0 : (rawRT * 100) / 1023;

    _leftStickX = (abs(rawLX) < STICKER_DEADZONE) ? 0 : constrain((rawLX * 100) / 511, -100, 100);
}

void Receiver::updateButtons() {
    uint8_t currentDpad = _controller->dpad();
    _dpadUp = (currentDpad & DPAD_UP) && !(_lastDpad & DPAD_UP);
    _dpadDown = (currentDpad & DPAD_DOWN) && !(_lastDpad & DPAD_DOWN);
    _lastDpad = currentDpad;

    uint16_t currentBtns = _controller->buttons();

    bool currentCircle = currentBtns & BUTTON_B;
    _circle = currentCircle && !_lastCircle;
    _lastCircle = currentCircle;

    bool currentCross = currentBtns & BUTTON_A;
    _lastCross = currentCross;

    bool currentSquare = currentBtns & BUTTON_X;
    _square = currentSquare && !_lastSquare;
    _lastSquare = currentSquare;

    bool currentTriangle = currentBtns & BUTTON_Y;
    _triangle = currentTriangle && !_lastTriangle;
    _lastTriangle = currentTriangle;

    bool currentL3 = currentBtns & BUTTON_THUMB_L;
    _l3 = currentL3 && !_lastL3;
    _lastL3 = currentL3;

    bool currentR3 = currentBtns & BUTTON_THUMB_R;
    _r3 = currentR3 && !_lastR3;
    _lastR3 = currentR3;

    bool currentR1 = currentBtns & BUTTON_SHOULDER_R;
    _r1 = currentR1 && !_lastR1;
    _lastR1 = currentR1;

    bool currentL1 = currentBtns & BUTTON_SHOULDER_L;
    _l1 = currentL1 && !_lastL1;
    _lastL1 = currentL1;

    // miscStart() lê MISC_BUTTON_START (Start/Options/+), um bitmask
    // separado de buttons() — não dá pra pegar via currentBtns acima.
    _start = _controller->miscStart();
}

void Receiver::applyFailsafe() {
    _leftTrigger = 0;
    _rightTrigger = 0;
    _leftStickX = 0;

    _lastDpad = 0;
    _lastCircle = false;
    _lastCross = false;
    _lastSquare = false;
    _lastTriangle = false;

    _dpadUp = false;
    _dpadDown = false;
    _circle = false;
    _square = false;
    _triangle = false;

    _lastL3 = false;
    _l3 = false;

    _lastR3 = false;
    _r3 = false;

    _lastR1 = false;
    _r1 = false;

    _lastL1 = false;
    _l1 = false;

    _start = false;
}