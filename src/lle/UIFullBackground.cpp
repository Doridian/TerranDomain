#include "UIFullBackground.h"

#include "ErrorSystem.h"
#include "GEBitmap.h"
#include "GERasterizer.h"
#include "GETexture.h"
#include "GETextureManager.h"
#include "GEWindow.h"
#include "UIForm.h"
#include "UIManager.h"
#include "UMath.h"

#include <stdlib.h>

UIFullBackground::UIFullBackground(const UString &textureFileName, U32 numberColumns, U32 numberRows, UIForm *form,
                                   U32 designedWidth, U32 designedHeight)
    : mTextureFileName(textureFileName), mForm(form), mNumberColumns(numberColumns), mNumberRows(numberRows)
{
    mBitmaps = new GEBitmap *[mNumberColumns * mNumberRows];
    mDesignedWidth = designedWidth;
    mDesignedHeight = designedHeight;
    for (U32 row = 0; row < mNumberRows; row++) {
        for (U32 column = 0; column < mNumberColumns; column++)
            mBitmaps[mNumberColumns * row + column] = 0;
    }
}

UIFullBackground::~UIFullBackground()
{
    UnloadBackground();
    delete[] mBitmaps;
}

S32 UIFullBackground::DrawBackground(const GERectangle &rectangle)
{
    S32 result = keseOK;
    GERectangle part;
    GERectangle tile;
    GERectangle textureRectangle;

    U32 screen = mForm->GetManager()->GetScreen();
    GEScreen *theScreen = mForm->GetManager()->GetRasterizer()->GetScreen(screen);
    U32 width = mBitmaps[0]->GetTexture(screen)->GetSurface()->GetWidth();
    U32 height = mBitmaps[0]->GetTexture(screen)->GetSurface()->GetHeight();
    textureRectangle = GERectangle(0.0f, 0.0f, (float)width, (float)height);

    float tileWidth = (float)mForm->GetManager()->GetRasterizer()->GetWindow(screen)->GetWidth()
        / (float)mDesignedWidth * width;
    float tileHeight = (float)mForm->GetManager()->GetRasterizer()->GetWindow(screen)->GetHeight()
        / (float)mDesignedHeight * height;
    U32 firstRow = UMFloor(rectangle.GetTop() / tileHeight);
    U32 lastRow = UMFloor(rectangle.GetBottom() / tileHeight);
    U32 firstColumn = UMFloor(rectangle.GetLeft() / tileWidth);
    U32 lastColumn = UMFloor(rectangle.GetRight() / tileWidth);
    if (lastRow >= mNumberRows)
        lastRow = mNumberRows - 1;
    if (lastColumn >= mNumberColumns)
        lastColumn = mNumberColumns - 1;

    for (U32 row = firstRow; row <= lastRow; row++) {
        for (U32 column = firstColumn; column <= lastColumn; column++) {
            U32 index = mNumberColumns * row + column;
            tile = GERectangle(GE2DPoint(column * tileWidth, row * tileHeight), tileWidth, tileHeight);
            if (tile.And(rectangle, part)) {
                mBitmaps[index]->ComputeStretchedCoordsAndScale(tile, part, textureRectangle, screen);
                mBitmaps[index]->SetLocation(part.GetTopLeft());
                result = mForm->GetManager()->GetRasterizer()->Draw(mBitmaps[index], screen);
            }
        }
    }
    return result;
}

S32 UIFullBackground::LoadBackground(const GETextureDescription &description)
{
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
            GETexture *texture = manager->LoadTexture(name, description);
            texture->SetStageAlphaMode(2, -1);
            texture->SetStageColorMode(2, -1);
            texture->SetStageMinFilterMode(1, -1);
            texture->SetStageMagFilterMode(1, -1);
            texture->SetStageMipFilterMode(1, -1);
            texture->SetStageMipMapBias(-0.75f, -1);
            texture->SetStageTextureAddressingMode(0, -1);
            mBitmaps[index] = new GEBitmap;
            mBitmaps[index]->SetTexture(texture, screen);
        }
    }
    return keseOK;
}

S32 UIFullBackground::UnloadBackground()
{
    for (U32 row = 0; row < mNumberRows; row++) {
        for (U32 column = 0; column < mNumberColumns; column++) {
            U32 index = mNumberColumns * row + column;
            if (mBitmaps[index] != 0) {
                mBitmaps[index]->Dereference();
                mBitmaps[index] = 0;
            }
        }
    }
    return keseOK;
}
