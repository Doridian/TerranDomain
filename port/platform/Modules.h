// The port's own side of the modules (Modules.cpp).
#ifndef TD_MODULES_H
#define TD_MODULES_H

#include "Platform.h"

// A plug-in that is linked in: what it has instead of the file of this name, by the names that src/ asks for.
typedef FARPROC (*PlatformFunction)(const char *name);
void PlatformAddPlugin(const char *file, PlatformFunction find);

// adds a character by its number, as UTF-8
void PlatformAppendCharacter(std::string &text, unsigned int c);

#endif
