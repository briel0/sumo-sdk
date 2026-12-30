#pragma once
#include <stddef.h>
#include <stdint.h>

// Esta struct é apenas um envelope de dados. Não aciona hardware nenhum.
// Positional precisa ser o primeiro (= 0): quem escreve só {pino, recolhe, arma}
// no profile deixa o resto zerado e cai em servo de posição.
enum class ServoKind : uint8_t {
    Positional, // ângulo = posição (ServoMechanism)
    Continuous  // servo 360: ângulo = velocidade/sentido (ContinuousServoMechanism)
};

struct ServoConfig {
    int pin;
    int retractAngle;
    int deployAngle;
    ServoKind kind;
    // Só pro Continuous: por quanto tempo girar pra armar e pra recolher.
    unsigned long deployMs;
    unsigned long retractMs;
};

struct MotionStep {
    int leftSpeed;            // Velocidade do motor esquerdo (-100 a 100). Negativo = ré.
    int rightSpeed;           // Velocidade do motor direito  (-100 a 100). Negativo = ré.
    unsigned long durationMs; // Quanto tempo manter essa velocidade (em milissegundos).
    // true = a duração escala com a distância escolhida no site (perto/médio/longe).
    // Quem escreve só {esq, dir, ms} deixa em false e o passo roda no tempo fixo.
    bool scalesWithDistance;
};

// Representa uma fita cassete completa (uma lista de passos)
struct MotionSequence {
    const MotionStep *steps;
    int numSteps;
};

// Um trecho da rota desenhada no site: gira no lugar e depois anda reto.
struct TrechoRota {
    int16_t giro; // graus, positivo = anti-horário visto de cima
    int16_t cm;   // negativo = ré, 0 = só o giro
};
// 8 pontos do desenho + o giro final.
static constexpr size_t MAX_TRECHOS_ROTA = 9;
// Id de abertura que o site manda no lugar da macro: abrir o combate com a
// rota desenhada. Quem a percorre é a estratégia, não o MotionPlayer.
static constexpr int ABERTURA_ROTA = 255;

// Botões do controle que podem disparar uma macro no RC. Cada robô escolhe a
// macro de cada um no RC_MACROS do seu rc.hpp. X (frentão), Start (polaridade)
// e os gatilhos têm função fixa e não entram aqui. Bola, setas pra cima e pra
// baixo e R3 controlam a arma: só ficam livres em robô sem arma.
enum class Botao {
    Quadrado,
    Triangulo,
    Bola,
    L1,
    R1,
    SetaEsquerda,
    SetaDireita,
    SetaCima,
    SetaBaixo,
    R3,
};

// Macro de botão que não faz nada.
static const MotionSequence SEM_MACRO = {nullptr, 0};

// Uma abertura do site: o nome que aparece lá e a macro de cada lado. As
// aberturas de cada robô ficam no ABERTURAS do macros.hpp dele.
struct Abertura {
    const char *nome;
    const MotionSequence &esquerda;
    const MotionSequence &direita;
};

// Uma busca do site: o id que chega em AutoStrategy::busca e o nome que
// aparece lá. As buscas de cada robô ficam no BUSCAS da classe do auto.hpp dele.
// Robô cuja busca é só configuração (Marola) usa esta forma.
struct OpcaoBusca {
    int id;
    const char *nome;
};

// Mesma coisa, ligada à função que executa a busca: Fn é o ponteiro de método
// do robô (ex.: void (ArruelaAuto::*)(const Leitura &)). Com isso a tabela é a
// única fonte da busca — id, nome no site e código — e o configure() não
// precisa de switch.
template <class Fn>
struct OpcaoBuscaFn {
    int id;
    const char *nome;
    Fn fn;
};

// Acha o id que veio do site na tabela. Id desconhecido cai na PRIMEIRA linha:
// nunca deixa o robô sem busca. Por isso a primeira linha é a busca padrão.
template <class Opcao, size_t N>
const Opcao &escolherBusca(const Opcao (&buscas)[N], int id) {
    for(const Opcao &b : buscas) {
        if(b.id == id) {
            return b;
        }
    }
    return buscas[0];
}

struct BotaoMacro {
    Botao botao;
    const MotionSequence &macro;
};

// Lado da abertura escolhido no site.
enum class Lado {
    Nenhum,
    Esquerda,
    Direita
};

// Distância até o adversário escolhida no site: só escala passos marcados.
enum class Distancia {
    Perto,
    Medio,
    Longe
};

// O pacote tático que o piloto manda pelo site. Quem converte os bytes do BLE
// pra cá é o BleConfigServer.
struct AutoStrategy {
    int macro = 0;            // Posição em Config::ABERTURAS
    Lado lado = Lado::Nenhum; // Nenhum toca a macro da esquerda
    int busca = 1;            // Id da busca; cada estratégia define os seus
    bool armar = false;       // Abre a arma na largada
    Distancia distancia = Distancia::Medio;
    unsigned int atrasoInicialMs = 0; // Espera parado entre a largada e a macro de abertura
    bool isNew = false;               // Chegou pacote novo do celular
};

enum class Direction {
    Left,
    Right
};

// Isso serve pra deixar mais fácil na hora de escrever as macros no profile
#define MACRO(...)                                                                                                     \
    []() -> MotionSequence {                                                                                           \
        static constexpr MotionStep steps[] = {__VA_ARGS__};                                                           \
        return {steps, (int)(sizeof(steps) / sizeof(steps[0]))};                                                       \
    }()
