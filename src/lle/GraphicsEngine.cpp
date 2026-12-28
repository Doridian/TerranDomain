#include "ErrorSystem.h"
#include "GEPixelFormat.h"
#include "GERasterizer.h"
#include "GEScreen.h"
#include "PIMModule.h"
#include "UFloat.h"
#include "UShutdown.h"

// The renderers' plug-ins, each with the function that makes its GERasterizer. The class's name is
// the original's (RTTI), the members' are ours.
class RasterizerWrapper {
public:
    RasterizerWrapper(PIMModule *module)
    {
        mModule = module;
        mGetRasterizer = (GetRasterizerFunction)module->GetEntry("RPIMGetRasterizer");
    }
    virtual ~RasterizerWrapper() { mModule->Unload(); }

    GERasterizer *GetRasterizer() { return mGetRasterizer(); }

private:
    typedef GERasterizer *(*GetRasterizerFunction)();

    GetRasterizerFunction mGetRasterizer;
    PIMModule *mModule;
};

ASSERT_SIZE(RasterizerWrapper, 0xc);

// Names of ours, but for GEInitialize.
HINSTANCE__ *GEScreen::sInstance;

void DeleteWrappers();
void GEShutdown(bool isNormal);

static std::vector<RasterizerWrapper *> sWrappers;

// How a pixel's format has a colour: how many of the eight bits are left out, and where the rest is.
struct PixelFormat {
    U32 mRedLoss;
    U32 mRedShift;
    U32 mGreenLoss;
    U32 mGreenShift;
    U32 mBlueLoss;
    U32 mBlueShift;
    U32 mAlphaLoss;
    U32 mAlphaShift;
};

static PixelFormat sPixelFormats[] = {
    { 0, 16, 0, 8, 0, 0, 0, 24 },       // kPixelFormatA8R8G8B8
    { 0, 16, 0, 8, 0, 0, 8, 0 },        // kPixelFormatX8R8G8B8
    { 4, 8, 4, 4, 4, 0, 4, 12 },        // kPixelFormatA4R4G4B4
    { 3, 10, 3, 5, 3, 0, 7, 15 },       // kPixelFormatA1R5G5B5
    { 3, 11, 3, 6, 3, 1, 7, 0 },        // kPixelFormatR5G5B5A1
    { 3, 10, 3, 5, 3, 0, 8, 0 },        // kPixelFormatX1R5G5B5
    { 3, 11, 3, 6, 3, 1, 8, 0 },        // kPixelFormatR5G5B5X1
    { 3, 11, 2, 5, 3, 0, 8, 0 },        // kPixelFormatR5G6B5
};

void DeleteWrappers()
{
    for (U32 i = 0; i < sWrappers.size(); i++)
        delete sWrappers[i];
    sWrappers.clear();
}

S32 GEInitialize(FSFileSpec &directory, HINSTANCE__ *const instance)
{
    PIMModule *module;
    RasterizerWrapper *wrapper;
    S32 result;

    URegisterShutdown(GEShutdown);
    GEScreen::sInstance = instance;
    GERasterizer::sRasterizers.clear();
    DeleteWrappers();
    result = PIMModule::GetFirstModule(directory, kPluginRasterizer, module);
    while (result == keseOK) {
        module->GetName();
        if (module->IsValid()) {
            wrapper = new RasterizerWrapper(module);
            sWrappers.push_back(wrapper);
            GERasterizer *rasterizer = wrapper->GetRasterizer();
            GERasterizer::sRasterizers.push_back(rasterizer);
            module->GetName();
        } else {
            module->GetName();
            module->Unload();
        }
        result = PIMModule::GetNextModule(module);
    }
    if (result == kErrorNoMoreFiles)
        result = keseOK;
    return result;
}

U32 GEPackColor(U32 format, const GEColor &color, float opacity)
{
    U32 red = URound(color.GetRed() * 255.0f);
    U32 green = URound(color.GetGreen() * 255.0f);
    U32 blue = URound(color.GetBlue() * 255.0f);
    U32 alpha = URound(opacity * 255.0f);

    return red >> sPixelFormats[format].mRedLoss << sPixelFormats[format].mRedShift
        | green >> sPixelFormats[format].mGreenLoss << sPixelFormats[format].mGreenShift
        | blue >> sPixelFormats[format].mBlueLoss << sPixelFormats[format].mBlueShift
        | alpha >> sPixelFormats[format].mAlphaLoss << sPixelFormats[format].mAlphaShift;
}

U32 GEPackColor(U32 format, U32 red, U32 green, U32 blue, U32 alpha)
{
    return red >> sPixelFormats[format].mRedLoss << sPixelFormats[format].mRedShift
        | green >> sPixelFormats[format].mGreenLoss << sPixelFormats[format].mGreenShift
        | blue >> sPixelFormats[format].mBlueLoss << sPixelFormats[format].mBlueShift
        | alpha >> sPixelFormats[format].mAlphaLoss << sPixelFormats[format].mAlphaShift;
}

void GEShutdown(bool)
{
    GERasterizer::sRasterizers.clear();
    DeleteWrappers();
}

unsigned char GEUnpackRed(U32 format, U32 pixel)
{
    return (unsigned char)(pixel >> sPixelFormats[format].mRedShift << sPixelFormats[format].mRedLoss);
}

unsigned char GEUnpackGreen(U32 format, U32 pixel)
{
    return (unsigned char)(pixel >> sPixelFormats[format].mGreenShift << sPixelFormats[format].mGreenLoss);
}

unsigned char GEUnpackBlue(U32 format, U32 pixel)
{
    return (unsigned char)(pixel >> sPixelFormats[format].mBlueShift << sPixelFormats[format].mBlueLoss);
}

unsigned char GEUnpackAlpha(U32 format, U32 pixel)
{
    return (unsigned char)(pixel >> sPixelFormats[format].mAlphaShift << sPixelFormats[format].mAlphaLoss);
}
