// EEUIBMapBackground: a scenario's or campaign's picture (.jpg or .tga) behind a form. It is cut into textures of at most
// 256 by 256, as many as it takes, and drawn over all of the background's rectangle.
#include "EEUIBMapBackground.h"

#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEScreen.h"
#include "../lle/GESurface.h"
#include "../lle/GETextureManager.h"
#include "Class_0052aa81.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"
#include "SavedGames.h"

#include <string.h>

const U32 kPieceSize = 256;                     // (our name)

S32 EEUIBMapBackground::DrawBackground(const GERectangle &rectangle)
{
    return UIBFull::DrawBackground(rectangle);
}

S32 EEUIBMapBackground::LoadBackground()
{
    GERectangle from;
    GERectangle where;
    U32 depth;
    GESurfaceDescription description;
    GESurfaceDescription pieceDescription;
    GETextureDescription textureDescription;

    textureDescription.mPixelDepth = 16;
    textureDescription.mMipLevelsToDrop = 0;
    textureDescription.mVolatility = 1;
    textureDescription.mFrameFormat = 0;
    textureDescription.mIs3DRenderable = false;
    textureDescription.mIsTransparencyEnabled = false;
    textureDescription.mHasAlpha = true;
    textureDescription.mCreateMIPMaps = true;

    UString extension;
    FSFileSpec directory;
    FSFileSpec *file = NULL;
    S32 result;
    GESurface *surface = GERasterizer::GetActiveRasterizer()->GetSecondarySurface(gUIManager->GetScreen());
    GESurface *image = NULL;
    GESurface *piece = NULL;
    GEScreen *screen = GERasterizer::GetActiveRasterizer()->GetScreen(gUIManager->GetScreen());

    description.mPixelFormat = surface->GetPixelFormat();
    description.mPixelDepth = surface->GetPixelDepth();
    description.mType = 4;
    description.mVolatility = 1;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    result = FUN_005408fc(mTextureFileName, UString(""), file);
    if (result != keseOK) {
        directory.SetVolume(gStartupVolume);
        directory.SetDirectory(gStartupDirectory);

        FSPath *path = new FSPath;
        path->AddDirectory(directory, true);
        result = path->FindFile(mTextureFileName, file);
        path->Dereference();
    }
    if (result == keseOK) {
        U32 width;
        U32 height;

        extension = file->GetFile().GetSubstring(file->GetFile().GetLength() - 4, 4);
        if (_stricmp(extension, ".tga") == 0) {
            result = GESurface::GetImageFileAttributes(*file, kImageFileTGA, description.mWidth, description.mHeight, depth);
            if (result == keseOK) {
                screen->CreateSurface(description, &image);
                result = image->Load(*file, kImageFileTGA);
            }
        } else {
            result = GESurface::GetImageFileAttributes(*file, kImageFileJPG, description.mWidth, description.mHeight, depth);
            if (result == keseOK) {
                screen->CreateSurface(description, &image);
                result = image->Load(*file, kImageFileJPG);
            }
        }
        if (result == keseOK) {
            width = description.mWidth;
            height = description.mHeight;

            U32 columns = width / kPieceSize;
            U32 rows = height / kPieceSize;

            if (width % kPieceSize != 0)
                columns++;
            if (height % kPieceSize != 0)
                rows++;
            pieceDescription = description;
            pieceDescription.mType = 5;
            pieceDescription.mWidth = kPieceSize;
            pieceDescription.mHeight = kPieceSize;
            SetNumberColumnsAndRows(columns, rows);
            textureDescription.mIs3DRenderable = pieceDescription.mIs3DRenderable;
            textureDescription.mPixelDepth = DAT_00918ea8.mValues.mGameBitDepth;
            textureDescription.mVolatility = pieceDescription.mVolatility;
            textureDescription.mIsTransparencyEnabled = pieceDescription.mIsTransparencyEnabled;
            mTextureDescription = textureDescription;
            mTextureRectangle = GERectangle(0.0f, 0.0f, (float)(width - 1), (float)(height - 1));
            for (U32 column = 0; column < columns; column++) {
                for (U32 row = 0; row < rows; row++) {
                    U32 left = column * kPieceSize;
                    U32 top = row * kPieceSize;
                    U32 right = left + kPieceSize;

                    if (right > width)
                        right = width;

                    U32 bottom = top + kPieceSize;

                    if (bottom > height)
                        bottom = height;
                    result = screen->CreateSurface(pieceDescription, &piece);
                    if (result == keseOK) {
                        from = GERectangle((float)left, (float)top, (float)right, (float)bottom);
                        where = GERectangle(0.0f, 0.0f, (float)(right - left), (float)(bottom - top));
                        result = image->CopyTo(piece, from, where, false);
                        if (result == keseOK) {
                            GETexture *texture = screen->GetTextureManager()->MakeTexture(piece);

                            if (texture != NULL)
                                SetBitmapTexture(texture, column, row);
                        }
                        piece->Dereference();
                    }
                }
            }
            image->Dereference();
        }
        if (file != NULL)
            delete file;
    }
    return result;
}
