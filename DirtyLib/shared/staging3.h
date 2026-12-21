#pragma once
// Staging3 packages select one checked game image at build time.
#ifdef DIRTYLIB_27535554
#include "staging_27535554.h"
#elif defined(DIRTYLIB_27397682)
#include "staging_27397682.h"
#else
#include "staging_27427751.h"
#endif
