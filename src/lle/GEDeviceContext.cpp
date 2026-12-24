#include "GEDeviceContext.h"

#include "../common/Platform.h"

HDC__ *GEDeviceContext::GetDeviceContext(HWND__ *window)
{
    return GetDC(window);
}

S32 GEDeviceContext::ReleaseDeviceContext(HWND__ *window, HDC__ *context)
{
    ReleaseDC(window, context);
    return 0;
}
