/*
    Definitions for statics whose home translation units belong to the OpenGL
    display layer, which the unit tests deliberately do not link.

    StavePosition.cpp pokes CDraw::forceCompileRedraw() when the key signature
    changes; the tests only need the variable to exist.
*/

#include "Draw.h"

int CDraw::m_forceCompileRedraw;
