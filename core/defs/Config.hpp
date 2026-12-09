#pragma once

// O robô é escolhido pelo env do platformio.ini: o custom_robot põe a pasta
// robots/<robo>/ no caminho de includes, e daqui sai o perfil dele (namespace
// Config). A estratégia do AUTO vem do auto.hpp da mesma pasta.

// Nesta ordem: as macros podem usar o que o robot.hpp define.
#include "robot.hpp"

#include "rc.hpp"

#include "macros.hpp"
