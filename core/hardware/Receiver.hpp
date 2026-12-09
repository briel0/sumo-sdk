#pragma once

#include <Arduino.h>
#include <Bluepad32.h>

class Receiver {
  public:
    Receiver();
    void init();
    void update();

    static void onConnected(ControllerPtr ctl);
    static void onDisconnected(ControllerPtr ctl);

    bool isConnected() const {
        return _controller != nullptr && _controller->isConnected();
    }

    int leftTrigger() const {
        return _leftTrigger;
    }
    int rightTrigger() const {
        return _rightTrigger;
    }

    int leftStickX() const {
        return _leftStickX;
    }

    bool dpadUp() const {
        return _dpadUp;
    }
    bool dpadDown() const {
        return _dpadDown;
    }

    bool dpadLeft() const {
        return _dpadLeft;
    }

    bool dpadRight() const {
        return _dpadRight;
    }

    bool l1() const {
        return _l1;
    }

    bool r1() const {
        return _r1;
    }

    bool circle() const {
        return _circle;
    }
    bool crossHeld() const {
        return _lastCross;
    }
    bool square() const {
        return _square;
    }
    bool triangle() const {
        return _triangle;
    }

    bool r3() const {
        return _r3;
    }

    // Nível, não borda — igual crossHeld(): "está segurando agora", não
    // "acabou de apertar". Start/Options não é usado em mais nada aqui, é
    // o modificador do combo pra ciclar a polaridade dos motores (ver
    // RCMode::handleMotorPolarity()).
    bool startHeld() const {
        return _start;
    }

  private:
    ControllerPtr _controller = nullptr;
    // Zonas mortas nas mesmas proporções do Briga (20 de 128 no stick, 20 de
    // 255 no gatilho). Acima delas a faixa é remapeada a partir de 0, então o
    // comando cresce suave em vez de pular direto pro valor da zona morta.
    static constexpr int STICK_DEADZONE = 80;   // de 512
    static constexpr int TRIGGER_DEADZONE = 80; // de 1023

    static int scaleTrigger(int raw);

    int _leftTrigger = 0;
    int _rightTrigger = 0;
    int _leftStickX = 0;

    bool _dpadUp = false;
    bool _dpadDown = false;
    bool _dpadLeft = false;
    bool _dpadRight = false;
    bool _l1 = false;
    bool _r1 = false;
    bool _circle = false;
    bool _square = false;
    bool _triangle = false;

    uint8_t _lastDpad = 0;
    bool _lastCircle = false;
    bool _lastCross = false;
    bool _lastSquare = false;
    bool _lastTriangle = false;

    bool _r3 = false;
    bool _lastR3 = false;
    bool _lastL1 = false;
    bool _lastR1 = false;

    bool _start = false;

    static Receiver *_instance;
    bool _pairingMode = true;

    void updateAxes();
    void updateButtons();
    void applyFailsafe();
};