// A renderer whose device writes down what it's told, and draws nothing.
#ifndef TESTS_DX7_DEVICE_H
#define TESTS_DX7_DEVICE_H

// private and protected are public here, and Difftest.h is included already
#include "../../src/dx7/DX7Rasterizer.h"
#include "../../src/lle/GETexture.h"

#include <string.h>

enum { kDeviceScreens = 2, kDeviceTextures = 24, kRendererSlots = 100 };

// DX7Rasterizer has a friend of this name (src/dx7/DeviceVectorInstances.cpp)
struct DeviceVectorInstances {
    typedef DX7Rasterizer::Device Device;
};
typedef DeviceVectorInstances::Device ScreenDevice;

class FakeDevice {
public:
    FakeDevice() { memset(this, 0, sizeof *this); }

    // For the next case: the renderer with this side's functions, and viewports of its own
    void Start(Test &t);
    void Finish();                              // what's left behind

    DX7Rasterizer *Get() { return (DX7Rasterizer *)mRenderer; }
    GETexture *GetTexture(U32 index) { return (GETexture *)mTextures[index]; }
    S32 GetTextureIndex(GETexture *texture)
    {
        return texture == 0 ? -1 : (S32)(((char *)texture - (char *)mTextures) / sizeof mTextures[0]);
    }

    U32 mRenderer[sizeof(DX7Rasterizer) / 4];
    void *mSlots[kRendererSlots];
    U32 mScreens[kDeviceScreens][sizeof(GERasterizer::Screen) / 4];
    U32 mDevices[kDeviceScreens][sizeof(ScreenDevice) / 4];
    GERasterizer::Screen *mScreenList[kDeviceScreens];
    ScreenDevice *mDeviceList[kDeviceScreens];
    U32 mTextures[kDeviceTextures][(sizeof(GETexture) + 3) / 4];
    D3DLIGHT7 mLights[MAX_LIGHTS];
    bool mIsBusy;                               // answers now and then that it is
};

extern FakeDevice gDevice;

// a vector of what is there already
template <class T>
void SetVector(std::vector<T> &items, T *first, U32 count)
{
    items.mFirst = first;
    items.mLast = first + count;
    items.mEnd = first + count;
}

#endif
