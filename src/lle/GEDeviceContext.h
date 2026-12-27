// GEDeviceContext: GDI's drawing on a window (lle's exports). Its locks, one
// for each window, are made but not used in this build.
#ifndef LLE_GEDEVICECONTEXT_H
#define LLE_GEDEVICECONTEXT_H

#include "ErrorSystem.h"
#include "LLEApi.h"
#include "TSScheduler.h"

#include <map>

struct HDC__;
struct HWND__;

class LLE_API GEDeviceContext {
public:
    static HDC__ *GetDeviceContext(HWND__ *window);         // 0 for the screen
    static S32 ReleaseDeviceContext(HWND__ *window, HDC__ *context);

#ifndef PORT
public:                         // private, but for the library's instances (*Instances.cpp)
#endif
    struct GEDCCriticalSection {
        GEDCCriticalSection()
        {
            ES_VERIFY_AT("\\SSSI Development\\Low-Level Engine\\Graphics Engine\\GEWindow.h", 48,
                         TSScheduler::CreateCriticalSection(this->mLock) == keseOK);
        }
        ~GEDCCriticalSection() { TSScheduler::DestroyCriticalSection(mLock); }

        TSCriticalSection *mLock;
    };

private:
    static std::map<HWND__ *, GEDCCriticalSection> sHDC;
    static GEDCCriticalSection sLock;
};

#endif
