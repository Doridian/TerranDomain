// Where the registry is kept (Registry.cpp).
#ifndef TD_REGISTRY_H
#define TD_REGISTRY_H

#include <string>

// a path of the system's; what's in the file replaces what was there
void PlatformOpenRegistry(const std::string &path);
void PlatformSaveRegistry();        // what isn't written yet, before the program ends

#endif
