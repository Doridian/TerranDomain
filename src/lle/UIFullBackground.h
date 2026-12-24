// UIFullBackground: a picture as large as the screen, from a grid of textures
// as UIBFull's, but not one of a form's backgrounds (lle's exports).
#ifndef LLE_UIFULLBACKGROUND_H
#define LLE_UIFULLBACKGROUND_H

#include "../common/Platform.h"
#include "GERectangle.h"
#include "UString.h"

class GEBitmap;
class UIForm;
struct GETextureDescription;

class LLE_API UIFullBackground {
public:
    UIFullBackground(const UString &textureFileName, U32 numberColumns, U32 numberRows, UIForm *form,
                     U32 designedWidth, U32 designedHeight);
    virtual ~UIFullBackground();

    virtual S32 LoadBackground(const GETextureDescription &description);
    virtual S32 DrawBackground(const GERectangle &rectangle);
    virtual S32 UnloadBackground();

private:
    UString mTextureFileName;                   // the names of the fields are ours
    UIForm *mForm;
    GEBitmap **mBitmaps;
    U32 mNumberColumns;
    U32 mNumberRows;
    U32 mDesignedWidth;                         // the screen's the textures were made for
    U32 mDesignedHeight;
};

ASSERT_SIZE(UIFullBackground, 0x2c);

#endif
