#pragma once

class Drive;

// Pilotagem própria de um robô no RC (ex.: assistida por giroscópio). O robô
// que tem uma declara, em robots/<robo>/rc_piloto.hpp, uma classe filha desta com
// o nome ActivePiloto; o main_rc.cpp a encontra sozinho. Sem esse arquivo, ou
// com disponivel() falso, vale a pilotagem padrão do RCMode.
class Piloto {
  public:
    virtual ~Piloto() = default;

    // No setup(), com o robô parado, antes do Bluetooth.
    virtual void init() = 0;
    virtual bool disponivel() const = 0;

    // Todo loop, mesmo quando outro (macro, frentão) está no comando.
    virtual void atualizar() = 0;

    // velocidade: -100 a 100 (negativa = ré, 0 = sem gatilho). stick: -100 a
    // 100, positivo = direita.
    virtual void dirigir(Drive &drive, int velocidade, int stick) = 0;

    // Outro está no comando dos motores: esquece o rumo que vinha segurando.
    virtual void soltar() = 0;
};
