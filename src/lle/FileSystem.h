// The File System's start: where the game runs from (lle's exports).
#ifndef LLE_FILESYSTEM_H
#define LLE_FILESYSTEM_H

#include "FSFileSpec.h"

extern LLE_API UString gStartupVolume;
extern LLE_API UString gStartupDirectory;

// A directory's path without its last backslash, taken apart.
LLE_API void FSGetVolumeAndDirectory(const UString &path, FSFileSpec &directory);

// The directory given, or the current one if there's none.
LLE_API void FSInitialize(const UString &directory);

#endif
