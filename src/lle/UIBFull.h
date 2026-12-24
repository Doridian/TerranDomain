// UIBFull: a picture as large as the form, from a grid of textures: the file's
// name is followed by the row and the column, both from 1 (lle's exports).
#ifndef LLE_UIBFULL_H
#define LLE_UIBFULL_H

#include "GEBitmap.h"
#include "UITextureBackground.h"

class LLE_API UIBFull : public UITextureBackground {
public:
    UIBFull(U32 id, const UString &textureFileName, const GETextureDescription &description,
            const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form, U32 drawPriority,
            U32 numberColumns, U32 numberRows, bool isVisible);
    virtual ~UIBFull();

    virtual S32 LoadBackground();
    virtual S32 DrawBackground(const GERectangle &rectangle);
    virtual S32 UnloadBackground();
    virtual void SetBitmapTexture(GETexture *texture, U32 column, U32 row);

    GEBitmap *GetBackgroundBitmap(U32 column, U32 row) const { return mBitmaps[mNumberColumns * row + column]; }
    U32 GetNumberColumns() const { return mNumberColumns; }
    U32 GetNumberRows() const { return mNumberRows; }
    void SetNumberColumnsAndRows(U32 numberColumns, U32 numberRows);

private:
    GEBitmap **mBitmaps;
    U32 mNumberColumns;
    U32 mNumberRows;
};

ASSERT_SIZE(UIBFull, 0x84);

#endif
