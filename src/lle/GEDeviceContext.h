// GEDeviceContext: GDI's drawing on a window (lle's exports). Its locks, one
// for each window, aren't used in this build.
#ifndef LLE_GEDEVICECONTEXT_H
#define LLE_GEDEVICECONTEXT_H

#include "LLEApi.h"

struct HDC__;
struct HWND__;

class LLE_API GEDeviceContext {
public:
    static HDC__ *GetDeviceContext(HWND__ *window);         // 0 for the screen
    static S32 ReleaseDeviceContext(HWND__ *window, HDC__ *context);
};

#endif
