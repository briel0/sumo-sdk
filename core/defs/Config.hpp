#pragma once

// Único ponto que escolhe o robô: o env do platformio.ini define ROBOT_<NOME>
// e daqui sai o perfil (namespace Config) e a estratégia autônoma dele.

#if defined(ROBOT_CAIPORA)
#include "caipora/Profile.hpp"

#include "caipora/CaiporaAuto.hpp"
using ActiveAuto = CaiporaAuto;

#elif defined(ROBOT_CAIPORA_RC)
// Firmware RC: sem estratégia autônoma, então sem ActiveAuto.
#include "caipora_rc/Profile.hpp"

#elif defined(ROBOT_SMOKER)
#include "smoker/Profile.hpp"

#include "smoker/SmokerAuto.hpp"
using ActiveAuto = SmokerAuto;

#elif defined(ROBOT_ARRUELA)
#include "arruela/Profile.hpp"

#include "arruela/ArruelaAuto.hpp"
using ActiveAuto = ArruelaAuto;

#elif defined(ROBOT_MAROLA)
#include "marola/Profile.hpp"

#include "marola/MarolaAuto.hpp"
using ActiveAuto = MarolaAuto;

#else
#error "ERRO CRÍTICO: Nenhum perfil de robô foi definido na compilação!"
#endif
