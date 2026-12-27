// DX7TnLRasterizer: what differs from DX7Rasterizer, the device and what it
// has to be able to do.
#include "DX7TnLRasterizer.h"

#include "../dx7/DX7Inlining.h"
#include "../dx7/DX7Screen.h"
#include "../dx7/DX7Surface.h"

#include "../lle/ErrorSystem.h"

#include <float.h>
#include <string.h>

const GUID IID_IDirect3DTnLHalDevice = {0xf5049e78, 0x4861, 0x11d2, {0xa4, 0x07, 0x00, 0xa0, 0xc9, 0x06, 0x29, 0xa8}};

#pragma optimize("", off)

HRESULT CALLBACK FindTnLDevice(char *, char *, D3DDEVICEDESC7 *description, void *parameter)
{
    bool *found = (bool *)parameter;
    HRESULT result = D3DENUMRET_OK;
    DWORD wanted = D3DDEVCAPS_HWTRANSFORMANDLIGHT | D3DDEVCAPS_HWRASTERIZATION;
    bool isHardware = (description->dwDevCaps & wanted) == wanted;
    if (isHardware) {
        *found = true;
        result = D3DENUMRET_CANCEL;
    }
    return result;
}

#pragma optimize("", on)

DX7TnLRasterizer::DX7TnLRasterizer(const UString &name) : DX7Rasterizer(name)
{
}

DX7TnLRasterizer::~DX7TnLRasterizer()
{
}

S32 DX7TnLRasterizer::ActivateTheScreen(U32 screen, GESurface *, GESurface *secondary, GETextureManager *, GEWindow *)
{
    S32 result;
    mDevices.size(), mDevices.size(), mDevices.size(), mDevices.size();
    DX7Surface *surface = dynamic_cast<DX7Surface *>(secondary);
    IDirect3D7 *direct3D = NULL;
    IDirect3DDevice7 *device = NULL;
    HRESULT error = ((IDirectDraw7 *)*AT(mDevices, screen)->mScreen)->QueryInterface(IID_IDirect3D7, (void **)&direct3D);
    if (error == DD_OK)
        error = direct3D->CreateDevice(IID_IDirect3DTnLHalDevice, *surface, &device);
    if (error == DD_OK) {
        AT(mDevices, screen)->mDirect3D = direct3D;
        AT(mDevices, screen)->mDevice = device;
        AT(mDevices, screen)->mViewport.dwX = 0;
        AT(mDevices, screen)->mViewport.dwY = 0;
        AT(mDevices, screen)->mViewport.dwWidth = surface->GetWidth();
        AT(mDevices, screen)->mViewport.dwHeight = surface->GetHeight();
        AT(mDevices, screen)->mViewport.dvMinZ = 0.0f;
        AT(mDevices, screen)->mViewport.dvMaxZ = 1.0f;
        device->SetViewport(&AT(mDevices, screen)->mViewport);
        device->SetRenderState(D3DRENDERSTATE_SPECULARENABLE, FALSE);
        device->SetRenderState(D3DRENDERSTATE_EXTENTS, FALSE);
        device->SetRenderState(D3DRENDERSTATE_CLIPPING, FALSE);
        device->SetRenderState(D3DRENDERSTATE_NORMALIZENORMALS, TRUE);
        device->SetRenderState(D3DRENDERSTATE_LOCALVIEWER, FALSE);
        device->SetRenderState(D3DRENDERSTATE_FOGVERTEXMODE, D3DFOG_LINEAR);
        device->SetRenderState(D3DRENDERSTATE_SPECULARMATERIALSOURCE, D3DMCS_MATERIAL);
        device->SetRenderState(D3DRENDERSTATE_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
        result = CreateVertexBuffers(screen);
        if (result == keseOK) {
            AT(mDevices, screen)->mCanModulateTextureAlpha = true;
            AT(mDevices, screen)->mStageCount = 1;
            AT(mDevices, screen)->mIsZBufferOn = TRUE;
            AT(mDevices, screen)->mIsZBufferWritten = true;
            AT(mDevices, screen)->mIsBlending = true;
            AT(mDevices, screen)->mBlendingSource = NO_STATE;
            AT(mDevices, screen)->mBlendingDestination = NO_STATE;
            AT(mDevices, screen)->mStage.mSurface = NULL;
            mDevices[screen]->mStage.mColorMode = NO_MODE;
            mDevices[screen]->mStage.mAlphaMode = NO_MODE;
            mDevices[screen]->mStage.mColorArgument1 = 0xffffffff;
            mDevices[screen]->mStage.mColorArgument2 = 0xffffffff;
            mDevices[screen]->mStage.mAlphaArgument1 = 0xffffffff;
            mDevices[screen]->mStage.mAlphaArgument2 = 0xffffffff;
            mDevices[screen]->mStage.mTextureAddressingMode = NO_FILTER;
            mDevices[screen]->mStage.mMinFilterMode = NO_FILTER;
            mDevices[screen]->mStage.mMagFilterMode = NO_FILTER;
            mDevices[screen]->mStage.mMipFilterMode = NO_FILTER;
            mDevices[screen]->mStage.mMipMapBias = FLT_MAX;
            mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        }
    } else {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

S32 DX7TnLRasterizer::CreateVertexBuffers(U32 screen)
{
    IDirect3D7 *direct3D = mDevices[screen]->mDirect3D;
    D3DVERTEXBUFFERDESC description;
    S32 result = keseOK;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwCaps = D3DVBCAPS_WRITEONLY;
    description.dwFVF = D3DFVF_STD_COLOR;
    description.dwNumVertices = VERTEX_BUFFER_SIZE;
    HRESULT error = direct3D->CreateVertexBuffer(&description, &mDevices[screen]->mVertexBuffer, 0);
    if (error != D3D_OK) {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

#pragma optimize("", off)

bool DX7TnLRasterizer::GetIsScreenValid(DX7Screen *screen)
{
    S32 returned = kErrorFailed;
    IDirect3D7 *direct3D = NULL;
    bool isFound = false;
    HRESULT theError = ((IDirectDraw7 *)*screen)->QueryInterface(IID_IDirect3D7, (void **)&direct3D);
    if (theError == DD_OK) {
        theError = direct3D->EnumDevices(FindTnLDevice, &isFound);
        if (theError == DD_OK) {
            if (isFound)
                returned = keseOK;
        } else {
            returned = kErrorNative;
            ESRecordNativeError(theError);
        }
        direct3D->Release();
    } else {
        returned = kErrorNative;
        ESRecordNativeError(theError);
    }
    return returned == keseOK;
}

#pragma optimize("", on)
