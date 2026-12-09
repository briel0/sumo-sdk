#pragma once
#include "RobotTypes.hpp"

// Caipora (RC) — macros. Este firmware é só RC: os botões que tocam cada uma
// estão no RC_MACROS do rc.hpp.
namespace Config {

    static const MotionSequence MACRO_FRENTAO = MACRO({100, 100, 170});

    static const MotionSequence MACRO_DIAGONAL = MACRO({-100, 100, 50}, {100, 100, 100});

}
