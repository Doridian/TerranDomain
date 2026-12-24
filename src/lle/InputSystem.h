// The input system's start (lle's exports): makes the keyboard and the mouse.
#ifndef LLE_INPUTSYSTEM_H
#define LLE_INPUTSYSTEM_H

#include "../common/Platform.h"
#include "LLEApi.h"

class GEWindow;
class ISKeyboard;
class ISMouse;
class UResourceFile;

// The keys' names are the resource file's from the first one's number on (one
// for each key, in ISKeyboard's order), or English without a file. The time
// between the presses of a double press is in milliseconds. kErrorNative when
// a device is missing: the other one may be there.
LLE_API S32 ISInitialize(HINSTANCE instance, GEWindow *window, UResourceFile *resources, U32 firstKeyName,
                         U32 doublePressTimeDelta);
LLE_API void ISSetDoublePressTimeDelta(U32 milliseconds);

LLE_API extern U32 gDoublePressTimeDelta;
LLE_API extern ISKeyboard *gISKeyboard;
LLE_API extern ISMouse *gISMouse;

#endif
