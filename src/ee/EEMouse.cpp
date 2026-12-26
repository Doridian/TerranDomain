#include "EEMouse.h"

#include "../lle/ErrorSystem.h"

static const char *DAT_008a7d20[kEEMousePointerCount] = {
    "Textures\\Convert Pointer.tga",
    "Textures\\Board Transport Pointer.tga",
    "Textures\\Leave Transport Pointer.tga",
    "Textures\\Calamity Pointer.tga",
    "Textures\\Invalid Calamity Pointer.tga",
    "Textures\\Rally Point Pointer.tga",
    "Textures\\Protected Conversion Pointer.tga",
    "Textures\\Protected Calamity Pointer.tga",
    "Textures\\Heal.tga",
    "Textures\\Invalid Heal.tga",
    "Textures\\Patrol Pointer.tga",
    "Textures\\Garrison Pointer.tga",
    "Textures\\Flare Pointer.tga",
    "Textures\\Attack Ground Pointer.tga"
};

EEMouse::EEMouse()
{
    for (U32 i = 0; i < kEEMousePointerCount; ++i)
        mUnknowna8[i] = NULL;
}

GESurface *EEMouse::FUN_005109e3(U32 pointer) const
{
    if (pointer >= kMousePointerCount && pointer <= kMousePointerCount + kEEMousePointerCount - 1)
        return mUnknowna8[pointer - kMousePointerCount];
    return RTSMouse::FUN_005109e3(pointer);
}

S32 EEMouse::FUN_00510abc(GEScreen *screen)
{
    S32 result = keseOK;

    for (U32 i = 0; i < kEEMousePointerCount && result == keseOK; ++i)
        result = FUN_005109f7(DAT_008a7d20[i], screen, mUnknowna8[i]);
    if (result == keseOK)
        result = RTSMouse::FUN_00510abc(screen);
    return result;
}

S32 EEMouse::FUN_00510e04()
{
    for (U32 i = 0; i < kEEMousePointerCount; ++i) {
        if (mUnknowna8[i] != NULL) {
            mUnknowna8[i]->Dereference();
            mUnknowna8[i] = NULL;
        }
    }
    return RTSMouse::FUN_00510e04();
}
