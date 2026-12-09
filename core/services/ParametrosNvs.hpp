#pragma once
#include "Parametros.hpp"

// Ponte entre os parâmetros (Parametros.hpp) e a NVS do ESP32, no namespace
// "parametros". Vale para os três firmwares (AUTO, RC e sensores): a NVS
// sobrevive à troca de firmware, então o que foi ajustado no site com o AUTO
// gravado vale também no RC e no teste de sensores.
namespace ParametrosNvs {

    // Chamar no setup(), logo depois do Serial.begin() e antes de qualquer
    // código usar os parâmetros.
    void carregar();

    // Grava na NVS o que foi mudado pelo site. false = alguma gravação falhou.
    bool salvar();

}
