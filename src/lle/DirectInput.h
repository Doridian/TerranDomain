// DirectInput for the files that call it: the original asks for version 7, but
// uses nothing that isn't in 3.
#ifndef LLE_DIRECTINPUT_H
#define LLE_DIRECTINPUT_H

#ifndef PORT
#include <windows.h>

#define DIRECTINPUT_VERSION 0x0700
#include <dinput.h>
#endif

#endif
