#pragma once
// DirtyLib packages select one checked game image at build time.
#ifdef DIRTYLIB_27700264
#include "staging_27700264.h"
#elif defined(DIRTYLIB_27535554)
#include "staging_27535554.h"
#else
#error Select public 27535554 or staging5 27700264
#endif
