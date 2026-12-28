#define private public
#define protected public
#include "../difftest/Difftest.h"

#include "Device.h"

FakeDevice gDevice;

// Direct3D's interfaces are a pointer to functions, and no more is needed of them
struct Interface {
    void **mFunctions;
    U32 mScreen;
};

static Test *sTest;
static void *sDeviceFunctions[64];
static void *sBufferFunctions[16];
static Interface sDevices[kDeviceScreens];
static Interface sBuffers[kDeviceScreens];
static D3DVERTEX_STD_COLOR sVertices[kDeviceScreens][VERTEX_BUFFER_SIZE + 8];
static U32 sLocks;

enum {                                          // of IDirect3DDevice7 and IDirect3DVertexBuffer7
    kSetTransform = 11,
    kSetMaterial = 16,
    kGetLight = 19,
    kSetRenderState = 20,
    kDrawPrimitiveVB = 31,
    kLock = 3,
    kUnlock = 4
};

static HRESULT Answer()
{
    return sTest->OneIn(10) ? DDERR_GENERIC : D3D_OK;
}
static HRESULT WINAPI SetTransform_(Interface *device, D3DTRANSFORMSTATETYPE which, D3DMATRIX *matrix)
{
    sTest->Put("SetTransform");
    sTest->Put(device->mScreen);
    sTest->Put((U32)which);
    sTest->Put(matrix, sizeof *matrix);
    return Answer();
}
static HRESULT WINAPI SetMaterial_(Interface *device, D3DMATERIAL7 *material)
{
    sTest->Put("SetMaterial");
    sTest->Put(device->mScreen);
    sTest->Put(material, sizeof *material);
    return Answer();
}
static HRESULT WINAPI GetLight_(Interface *device, DWORD index, D3DLIGHT7 *light)
{
    sTest->Put("GetLight");
    sTest->Put(device->mScreen);
    sTest->Put(index);
    *light = gDevice.mLights[index];
    return D3D_OK;
}
static HRESULT WINAPI SetRenderState_(Interface *device, D3DRENDERSTATETYPE which, DWORD value)
{
    sTest->Put("SetRenderState");
    sTest->Put(device->mScreen);
    sTest->Put((U32)which);
    sTest->Put(value);
    return Answer();
}
static HRESULT WINAPI DrawPrimitiveVB_(Interface *device, D3DPRIMITIVETYPE type, Interface *buffer, DWORD first,
                                       DWORD count, DWORD flags)
{
    sTest->Put("DrawPrimitiveVB");
    sTest->Put(device->mScreen);
    sTest->Put(buffer->mScreen);
    sTest->Put((U32)type);
    sTest->Put(first);
    sTest->Put(count);
    sTest->Put(flags);
    sTest->Put(sLocks);
    if (first <= VERTEX_BUFFER_SIZE && count <= VERTEX_BUFFER_SIZE - first)
        sTest->Put(&sVertices[buffer->mScreen][first], count * sizeof(D3DVERTEX_STD_COLOR));
    return gDevice.mIsBusy && sTest->OneIn(3) ? DDERR_WASSTILLDRAWING : Answer();
}
static HRESULT WINAPI Lock_(Interface *buffer, DWORD flags, void **vertices, DWORD *size)
{
    sTest->Put("Lock");
    sTest->Put(buffer->mScreen);
    sTest->Put(flags);
    sTest->Put(size == NULL);
    if (gDevice.mIsBusy && sTest->OneIn(3)) {
        *vertices = NULL;
        return sTest->OneIn(2) ? DDERR_SURFACEBUSY : D3D_OK;
    }
    *vertices = sVertices[buffer->mScreen];
    sLocks++;
    return D3D_OK;
}
static HRESULT WINAPI Unlock_(Interface *buffer)
{
    sTest->Put("Unlock");
    sTest->Put(buffer->mScreen);
    sLocks--;
    return Answer();
}
static void WrongFunction() { sTest->Put("another function"); }

static void __fastcall SetTexture_(DX7Rasterizer *, int, GETexture *texture, U32 screen)
{
    sTest->Put("SetTexture");
    sTest->Put(gDevice.GetTextureIndex(texture));
    sTest->Put(screen);
}
static void __fastcall SetShadingColorSource_(DX7Rasterizer *, int, U32 source, U32 screen)
{
    sTest->Put("SetShadingColorSource");
    sTest->Put(source);
    sTest->Put(screen);
}

// The place of a virtual function: a pointer to it is to mov eax, [ecx]; jmp [eax + place]
template <class F>
static U32 SlotOf(F function)
{
    union {
        F mFunction;
        const unsigned char *mThunk;
    } both;
    both.mFunction = function;
    return (both.mThunk[3] == 0x60 ? both.mThunk[4] : *(const U32 *)(both.mThunk + 4)) / 4;
}

void FakeDevice::Start(Test &t)
{
    U32 i;

    sTest = &t;
    for (i = 0; i < 64; i++)
        sDeviceFunctions[i] = (void *)WrongFunction;
    for (i = 0; i < 16; i++)
        sBufferFunctions[i] = (void *)WrongFunction;
    sDeviceFunctions[kSetTransform] = (void *)SetTransform_;
    sDeviceFunctions[kSetMaterial] = (void *)SetMaterial_;
    sDeviceFunctions[kGetLight] = (void *)GetLight_;
    sDeviceFunctions[kSetRenderState] = (void *)SetRenderState_;
    sDeviceFunctions[kDrawPrimitiveVB] = (void *)DrawPrimitiveVB_;
    sBufferFunctions[kLock] = (void *)Lock_;
    sBufferFunctions[kUnlock] = (void *)Unlock_;
    sLocks = 0;

    memset(this, 0, sizeof *this);
    memcpy(mSlots, t.Address("DX7Rasterizer::vftable"), sizeof mSlots);
    mSlots[SlotOf(&DX7Rasterizer::SetTexture)] = (void *)SetTexture_;
    mSlots[SlotOf(&DX7Rasterizer::SetShadingColorSource)] = (void *)SetShadingColorSource_;
    *(void ***)mRenderer = mSlots;
    for (i = 0; i < kDeviceTextures; i++)
        GetTexture(i)->mReferenceCount = 1 << 20;
    for (i = 0; i < kDeviceScreens; i++) {
        mScreenList[i] = (GERasterizer::Screen *)mScreens[i];
        mDeviceList[i] = (ScreenDevice *)mDevices[i];
        sDevices[i].mFunctions = sDeviceFunctions;
        sDevices[i].mScreen = i;
        sBuffers[i].mFunctions = sBufferFunctions;
        sBuffers[i].mScreen = i;
        mDeviceList[i]->mDevice = (IDirect3DDevice7 *)&sDevices[i];
        mDeviceList[i]->mVertexBuffer = (IDirect3DVertexBuffer7 *)&sBuffers[i];
        mDeviceList[i]->mVertexCount = t.OneIn(3) ? 0 : t.Random(0, VERTEX_BUFFER_SIZE);
        mScreenList[i]->mScenePolyCount = t.Random(0, 9);
    }
    SetVector(Get()->mScreens, mScreenList, kDeviceScreens);
    SetVector(Get()->mDevices, mDeviceList, kDeviceScreens);
    memset(sVertices, 0xcd, sizeof sVertices);
    mIsBusy = t.OneIn(4);
}

void FakeDevice::Finish()
{
    U32 sum = 0;

    // all that was written, drawn or not
    for (U32 i = 0; i < sizeof sVertices / 4; i++)
        sum = sum * 31 + ((U32 *)sVertices)[i];
    sTest->Put(sum);
    sTest->Put(sLocks);
    for (U32 screen = 0; screen < kDeviceScreens; screen++) {
        sTest->Put(mScreenList[screen]->mScenePolyCount);
        sTest->Put(mDeviceList[screen]->mVertexCount);
        sTest->Put(mDeviceList[screen]->mHasViewportChanged);
        sTest->Put(mDeviceList[screen]->mIsIn3DMode);
    }
}
