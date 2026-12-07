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

    void setServoAngle(int index, int angle);

    /**
    @brief Marca as armas como desarmadas sem mexer em servo nenhum. Pra quem já levou o servo pra posição de
   recolhido por fora (setServoAngle()), que sozinho deixa o sistema como "armado".
    */
    void markRetracted() {
        _deployed = false;
    }

  private:
    static constexpr int MAX = 4;

    Mechanism *_servos[MAX] = {nullptr};
    int _servoCount = 0;

    bool _deployed = false;

    void deployAll();
    void retractAll();
};
