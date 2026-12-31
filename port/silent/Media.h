// What CoCreateInstance can make, which is nothing unless something is there for it (port/music/).
#ifndef TD_SILENT_MEDIA_H
#define TD_SILENT_MEDIA_H

#include <windows.h>

extern bool (*gMakeObject)(REFCLSID what, void **made);         // false for what it doesn't know

#endif
