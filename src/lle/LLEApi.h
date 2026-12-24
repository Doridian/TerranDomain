// lle exports its classes whole, and ee and the plug-ins import them. Most of
// the small members are inline in the headers: exporting the class is what
// puts a copy of each in lle.
#ifndef LLE_LLEAPI_H
#define LLE_LLEAPI_H

#include "../common/Types.h"

#if defined(PORT)
#define LLE_API
#elif defined(LLE_BUILD)
#define LLE_API __declspec(dllexport)
#else
#define LLE_API __declspec(dllimport)
#endif

#endif
