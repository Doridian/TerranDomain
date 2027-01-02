#include "UIBFull.h"

#include "ErrorSystem.h"
#include "GERasterizer.h"
#include "GETexture.h"
#include "GEWindow.h"
#include "UIForm.h"
#include "UIManager.h"
#include "UMath.h"

#include <stdlib.h>

UIBFull::UIBFull(U32 id, const UString &textureFileName, const GETextureDescription &description,
                 const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form, U32 drawPriority,
                 U32 numberColumns, U32 numberRows, bool isVisible)
    : UITextureBackground(id, textureFileName, description, textureRectangle, layout, form, drawPriority, isVisible)
{
    mBitmaps = 0;
    SetNumberColumnsAndRows(numberColumns, numberRows);
}

UIBFull::~UIBFull()
{
    for (U32 row = 0; row < mNumberRows; row++) {
        for (U32 column = 0; column < mNumberColumns; column++)
            mBitmaps[mNumberColumns * row + column]->Dereference();
    }
    delete[] mBitmaps;
}

// The texture's rectangle is the part of the first texture that the form shows
// one of, more or less: the tiles get larger with the form.
S32 UIBFull::DrawBackground(const GERectangle &rectangle)
{
    GERectangle part;
    S32 result = keseOK;
    GERectangle clipped;
    GERectangle tile;
    GERectangle textureRectangle;

    clipped = mForm->GetRectangle();
    clipped.And(rectangle);
    U32 screen = mForm->GetManager()->GetScreen();
    GEWindow *window = mForm->GetManager()->GetRasterizer()->GetWindow(screen);
    float width = (KEPT)mBitmaps[0]->GetTexture(screen)->GetSurface()->GetWidth();
    KEPT height = (KEPT)mBitmaps[0]->GetTexture(screen)->GetSurface()->GetHeight();
    textureRectangle = GERectangle(0.0f, 0.0f, (KEPT)width, (KEPT)height);

    GERectangle whole = mForm->GetRectangle();
    float tileWidth = (whole.GetWidth() + 1.0f) / mTextureRectangle.GetWidth() * width;
#ifdef PORT
    KEPT exactTileHeight = (whole.GetHeight() + 1.0f) / mTextureRectangle.GetHeight() * height;
    float tileHeight = exactTileHeight;
#else
    float tileHeight = (whole.GetHeight() + 1.0f) / mTextureRectangle.GetHeight() * height;
#define exactTileHeight tileHeight
#endif
    U32 firstRow = UMFloor((clipped.GetTop() - whole.GetTop()) / exactTileHeight);
    U32 lastRow = UMFloor((clipped.GetBottom() - whole.GetTop()) / tileHeight);
    U32 firstColumn = UMFloor((clipped.GetLeft() - whole.GetLeft()) / tileWidth);
    U32 lastColumn = UMFloor((clipped.GetRight() - whole.GetLeft()) / tileWidth);
    if (lastRow >= mNumberRows)
        lastRow = mNumberRows - 1;
    if (lastColumn >= mNumberColumns)
        lastColumn = mNumberColumns - 1;

    for (U32 row = firstRow; row <= lastRow; row++) {
        for (U32 column = firstColumn; column <= lastColumn; column++) {
            U32 index = mNumberColumns * row + column;
#ifdef PORT
            // the location is in registers, and so is the height less one
            KEPT left = column * tileWidth + whole.GetLeft();
            KEPT top = row * tileHeight + whole.GetTop();
            float acrossTile = tileWidth - 1.0f;
            tile = GERectangle(left, top, acrossTile + left, tileHeight - 1.0f + top);
#else
            GE2DPoint location(column * tileWidth + whole.GetLeft(), row * tileHeight + whole.GetTop());
            tile = GERectangle(location, tileWidth, tileHeight);
#endif
            if (tile.And(clipped, part)) {
                mBitmaps[index]->ComputeStretchedCoordsAndScale(tile, part, textureRectangle, screen);
                mBitmaps[index]->SetLocation(part.GetTopLeft());
                mBitmaps[index]->SetOpacity(mForm->GetFadeOpacity());
                result = mForm->GetManager()->GetRasterizer()->Draw(mBitmaps[index], screen);
            }
        }
    }
    return result;
}

S32 UIBFull::LoadBackground()
{
    GETextureDescription description = mTextureDescription;
    UString columnName;
    UString rowName;
    UString name;
    U32 screen = mForm->GetManager()->GetScreen();
    GETextureManager *manager = mForm->GetManager()->GetRasterizer()->GetScreen(screen)->GetTextureManager();
    char digits[4];

    for (U32 row = 0; row < mNumberRows; row++) {
        _itoa(row + 1, digits, 10);
        rowName = digits;
        for (U32 column = 0; column < mNumberColumns; column++) {
            U32 index = mNumberColumns * row + column;
            _itoa(column + 1, digits, 10);
            columnName = digits;
            name = mTextureFileName + "_" + rowName + "_" + columnName;
#ifdef PORT
            // The Art of Conquest's names can have an extension: it stays at the end
            const char *extension = strrchr(mTextureFileName, '.');
            if (extension != NULL)
                name = mTextureFileName.GetIndexedSubstring(0, extension - (const char *)mTextureFileName - 1) + "_" + rowName + "_"
                    + columnName + extension;
#endif
            GETexture *texture = manager->LoadTexture(name, description);
            texture->SetStageAlphaMode(2, -1);
            texture->SetStageColorMode(2, -1);
            texture->SetStageMinFilterMode(1, -1);
            texture->SetStageMagFilterMode(1, -1);
            texture->SetStageMipFilterMode(1, -1);
            texture->SetStageMipMapBias(-0.75f, -1);
            texture->SetStageTextureAddressingMode(0, -1);
            mBitmaps[index]->SetTexture(texture, screen);
        }
    }
    return keseOK;
}

void UIBFull::SetBitmapTexture(GETexture *texture, U32 column, U32 row)
{
    mForm->LockDrawBackground();
    mBitmaps[mNumberColumns * row + column]->SetTexture(texture, mForm->GetManager()->GetScreen());
    mForm->UnlockDrawBackground();
}

void UIBFull::SetNumberColumnsAndRows(U32 numberColumns, U32 numberRows)
{
    if (mBitmaps != 0) {
        for (U32 row = 0; row < mNumberRows; row++) {
            for (U32 column = 0; column < mNumberColumns; column++)
                mBitmaps[mNumberColumns * row + column]->Dereference();
        }
        delete[] mBitmaps;
    }
    mNumberColumns = numberColumns;
    mNumberRows = numberRows;
    mBitmaps = new GEBitmap *[mNumberColumns * mNumberRows];
    for (U32 row = 0; row < mNumberRows; row++) {
        for (U32 column = 0; column < mNumberColumns; column++) {
            U32 index = mNumberColumns * row + column;
            mBitmaps[index] = new GEBitmap;
        }
    }
}

S32 UIBFull::UnloadBackground()
{
    U32 screen = mForm->GetManager()->GetScreen();

    for (U32 row = 0; row < mNumberRows; row++) {
        for (U32 column = 0; column < mNumberColumns; column++) {
            U32 index = mNumberColumns * row + column;
            if (mBitmaps[index] != 0 && mBitmaps[index]->GetTexture(screen) != 0)
                mBitmaps[index]->SetTexture(0, screen);
        }
    }
    return keseOK;
}
