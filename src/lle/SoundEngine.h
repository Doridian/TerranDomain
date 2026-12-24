// The sound engine's start and end (lle's exports; the file's name is ours).
#ifndef LLE_SOUNDENGINE_H
#define LLE_SOUNDENGINE_H

#include "LLEApi.h"

class FSFileSpec;
class GEWindow;

// Makes a SEMixer of each sound plug-in in the directory, and a SECD of each CD
// drive if they're wanted. kErrorNotFound if no plug-in works: the one there is
// doesn't without a sound device.
LLE_API S32 SEInitialize(const FSFileSpec &directory, GEWindow *window, bool useCDs);

#endif
