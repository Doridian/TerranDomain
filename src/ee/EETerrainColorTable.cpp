#include "EETerrainColorTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/GEPixelFormat.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEScreen.h"
#include "../lle/GESurface.h"
#include "../lle/GETextureManager.h"
#include "Class_0052aa81.h"
#include "EmpireEarth.h"

#define SOURCE "C:\\sssi development\\Empire Earth\\Database\\EETerrainColorTable.cpp"

const S32 kPicturePixels = 16;                      // a side of the palette's picture (our name)

std::vector<EETerrainColorTable *> EETerrainColorTable::DAT_008d1fa8;

EETerrainColorTable::EETerrainColorTable()
{
}

S32 EETerrainColorTable::Create()
{
    GESurfaceDescription description;
    UString name;
    GESurface *surface = NULL;
    FSFileSpec *theFile = NULL;
    S32 theResult;

    description.mType = kSurfacePlain;
    description.mPixelFormat = kPixelFormatA8R8G8B8;
    description.mPixelDepth = 32;
    description.mVolatility = 0;
    description.mWidth = kPicturePixels;
    description.mHeight = kPicturePixels;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    theResult = DAT_00919794->GetScreen(DAT_00918ea8.mValues.mScreenID)->CreateSurface(description, &surface);
    ES_VERIFY_AT(SOURCE, 76, theResult == keseOK);

    name = UString("textures\\ColorPalette.tga");
    theResult = gTextureManager->GetTexturePath()->FindFile(name, theFile);
    ES_VERIFY_AT(SOURCE, 81, theResult == keseOK);
    ES_VERIFY_AT(SOURCE, 82, theFile != NULL);
    theResult = surface->Load(*theFile, kImageFileTGA);
    ES_VERIFY_AT(SOURCE, 84, theResult == keseOK);
    delete theFile;

    surface->Lock();

    U32 *pixels = (U32 *)surface->GetMemoryAddress();
    U32 pixelsPerRow = surface->GetBytesPerRow() / sizeof(U32);

    if (theResult == keseOK) {
        U32 count = surface->GetWidth() * surface->GetHeight();

        DAT_008d1fa8.resize(count);
        for (U32 i = 0; i < count; i++) {
            EETerrainColorTable *color = new EETerrainColorTable;
            U32 pixel = pixels[i / kPicturePixels * pixelsPerRow + i % kPicturePixels];

            color->mColor.SetRed(GEUnpackRed(kPixelFormatA8R8G8B8, pixel) * (float)(1.0f / 255.0f));
            color->mColor.SetGreen(GEUnpackGreen(kPixelFormatA8R8G8B8, pixel) * (float)(1.0f / 255.0f));
            color->mColor.SetBlue(GEUnpackBlue(kPixelFormatA8R8G8B8, pixel) * (float)(1.0f / 255.0f));
            DAT_008d1fa8[i] = color;
        }
    }
    surface->Unlock();
    surface->Dereference();
    return theResult;
}

void EETerrainColorTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1fa8.size(); i++)
        delete DAT_008d1fa8[i];
    DAT_008d1fa8.resize(0);
}
