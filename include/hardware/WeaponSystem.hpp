#pragma once

class Mechanism;
struct ServoConfig;

class WeaponSystem {
  public:
    void init();
    void addServo(Mechanism *servo);

    /**
    @brief Cria o mecanismo certo pro tipo declarado no profile (posição ou contínuo) e adiciona. Não inicializa
   — chamar init() depois de adicionar todos.
    */
    void addServo(const ServoConfig &config);

    void deploy();
    void retract();
    void update();
    bool isDeployed() const {
        return _deployed;
    }

  private:
    static constexpr int MAX = 4;

    Mechanism *_servos[MAX] = {nullptr};
    int _servoCount = 0;

    bool _deployed = false;

    void deployAll();
    void retractAll();
};
