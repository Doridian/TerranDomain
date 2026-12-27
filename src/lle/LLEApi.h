// lle exports its classes whole, and ee and the plug-ins import them. Most of
// the small members are inline in the headers: exporting the class is what
// puts a copy of each in lle.
#ifndef LLE_LLEAPI_H
#define LLE_LLEAPI_H

#include "../common/Types.h"

#if defined(PORT) || defined(LLE_EXPORTS_NOTHING)       // the latter: *Instances.cpp want no other members of a class
#define LLE_API
#elif defined(LLE_BUILD)
#define LLE_API __declspec(dllexport)
#else
#define LLE_API __declspec(dllimport)
#endif

#ifndef PORT
// VC6 knows of it once it is declared: a deleting destructor calls it for an array then, else delete
void operator delete[](void *items);
#endif

#endif
