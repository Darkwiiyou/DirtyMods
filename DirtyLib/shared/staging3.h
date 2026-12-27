#pragma once
// Staging3 packages select one checked game image at build time.
#ifdef DIRTYLIB_27700264
#include "staging_27700264.h"
#elif defined(DIRTYLIB_27678834)
#include "staging_27678834.h"
#elif defined(DIRTYLIB_27634278)
#include "staging_27634278.h"
#elif defined(DIRTYLIB_27601761)
#include "staging_27601761.h"
#elif defined(DIRTYLIB_27535554)
#include "staging_27535554.h"
#elif defined(DIRTYLIB_27397682)
#include "staging_27397682.h"
#else
#include "staging_27427751.h"
#endif
