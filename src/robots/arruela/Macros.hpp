#pragma once
#include "RobotTypes.hpp"

// Arruela — a tática: aberturas, tabelas indexadas pelo id do site e o
// perfil que o painel lê.
namespace Config {

    // Distância até o adversário na largada, escolhida no site. Nenhuma macro
    // deste robô marca passos com `true` (scalesWithDistance), então 100% =
    // sem efeito. Ver o Marola para o uso de verdade.
    static constexpr int DISTANCIA_PERTO_PCT = 100;
    static constexpr int DISTANCIA_LONGE_PCT = 100;

    static const MotionSequence MACRO_FRENTAO = MACRO(
        {100, 100, 200},);

    static const MotionSequence MACRO_FRENTINHA = MACRO(
        {100, 100, 60},);

    static const MotionSequence MACRO_RECUO = MACRO(
        {-80, -80, 60},);

    // Fugas de borda: o ArruelaAuto toca uma delas quando um QRE1113 ve a
    // linha branca. O nome e o lado do sensor que viu — a fuga gira pro lado
    // oposto.
    static const MotionSequence MACRO_FUGA_LINHA_ESQUERDA = MACRO(
        {-100, -100, 150}, // Da re com tudo
        {100, -100, 180}   // Gira pra direita pra fugir
    );

    static const MotionSequence MACRO_FUGA_LINHA_DIREITA = MACRO(
        {-100, -100, 150}, // Da re com tudo
        {-100, 100, 180}   // Gira pra esquerda pra fugir
    );

    static const MotionSequence MACRO_CURVINHA_ESQUERDA = MACRO(
        {-100, 100, 70},
        {100, 50, 180}, 
        {100, -100, 180});

    static const MotionSequence MACRO_CURVINHA_DIREITA = MACRO(
        {-100, 100, 70},
        {50, 100, 180}, 
        {-100, 100, 180});

    static const MotionSequence MACRO_CURVAO_ESQUERDA = MACRO(
        {-100, 100, 70},
        {100, 40, 500}
    );

    static const MotionSequence MACRO_CURVAO_DIREITA = MACRO(
        {100, -100, 70},
        {40, 100, 500}
    );

    // Macro vazia: o MotionPlayer pula o saque cego e o robo cai direto no combate.
    static const MotionSequence MACRO_SEM_SAQUE = {nullptr, 0};

    // Placeholder pra calibrar em bancada: dá ré e volta com tudo. Valores
    // (velocidade/duração) ainda não ajustados.
    static const MotionSequence MACRO_REVENGE = MACRO(
        {100, 100, 460},
        {100, -100, 150},
        {100, 100, 250}, 
        {100,-100,150});

    // Tabela de macros mapeadas pelo ID que vem do site (0 = Frentão, 1 = Curvão, 2 = Sem Saque, 3 = Frentinha,
    // 4 = Recuo, 5 = Curvinha, 6 = Revenge)
    static const MotionSequence *const TABELA_MACROS_ESQ[] = {
        &MACRO_FRENTAO, &MACRO_CURVAO_ESQUERDA,   &MACRO_SEM_SAQUE, &MACRO_FRENTINHA,
        &MACRO_RECUO,   &MACRO_CURVINHA_ESQUERDA, &MACRO_REVENGE};

    static const MotionSequence *const TABELA_MACROS_DIR[] = {
        &MACRO_FRENTAO, &MACRO_CURVAO_DIREITA,   &MACRO_SEM_SAQUE, &MACRO_FRENTINHA,
        &MACRO_RECUO,   &MACRO_CURVINHA_DIREITA, &MACRO_REVENGE};

    // Sem indentação de propósito: essa string vai inteira pra uma BLE
    // characteristic (BleConfigServer, CMD_GET_PROFILE) e o Bluedroid do
    // ESP32 tem um teto rígido de ESP_GATT_MAX_ATTR_LEN = 600 bytes por
    // characteristic — acima disso setValue() falha em silêncio (só loga
    // erro) e o app lê o valor antigo. Indentado, esse mesmo JSON passava
    // de 600 bytes com 6 macros + 5 buscas. Se for adicionar itens, prefira
    // nomes curtos a reindentar.
    // Formato compacto, sem espaço nenhum: em "macros" o id é a posição na lista
    // (a mesma das TABELA_MACROS_*), e em "searches" cada item é [id, nome].
    static constexpr const char *UI_PROFILE_JSON =
        R"({"robot_name":"Arruela",)"
        R"("macros":["FRENTÃO","CURVÃO","SEM SAQUE","FRENTINHA","RECUO","CURVINHA","REVENGE"],)"
        R"("searches":[[1,"BUSCA PADRÃO"],[2,"BUSCA LENTA"],[3,"BUSCA POR DISTÂNCIA"],[4,"BUSCA GATO PRETO"],)"
        R"([5,"BUSCA BALA TENSA"],[6,"BUSCA PINBALL"],)"
        R"([7,"BUSCA PINBALL ASA"]],)"
        R"("has_weapons":false})";

}
