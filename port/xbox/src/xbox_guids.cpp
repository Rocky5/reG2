// DirectInput and DirectPlay GUID definitions for Original Xbox (OXDK).
#define XBOX_NO_WIN32_REDIRECT
#include <xtl.h>
#include <xbox_win32_extra.hpp>

#undef DEFINE_GUID
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) \
    extern "C" const GUID name = {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}

#include <dinput.h>
#include <dplay.h>
#include <dplobby.h>
