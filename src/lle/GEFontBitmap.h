// GEFontBitmap: a font's characters on textures (lle's exports), to draw a text as polygons. Only the
// characters of one byte: a text of the multibyte code pages needs GDI.
#ifndef LLE_GEFONTBITMAP_H
#define LLE_GEFONTBITMAP_H

#include "GERectangle.h"
#include "GETextureCoordinate.h"
#include "UReferenceCounter.h"

#include <vector>

class GEBitmap;
class GEFont;
class GERasterizer;
class GEScreen;
class GESurface;
class GEText;
class GETexture;

class LLE_API GEFontBitmap : public UReferenceCounter {
public:
    GEFontBitmap(GERasterizer *rasterizer, GEFont *font, U32 screen);

    bool operator==(GEFont *font);
    S32 Draw(GEText *text, GERasterizer *rasterizer, U32 screen);
    S32 Draw(GEText *text, const GERectangle &clip, GERasterizer *rasterizer, U32 screen);

protected:
    virtual ~GEFontBitmap();

private:
    GETexture *CreateNewFontTexture(GEScreen *screen);
    S32 CreateSurfaceAlpha(GESurface *surface);

public:         // for the library's instances (*Instances.cpp)
    struct Character {
        GETextureCoordinate mTopLeftCorner;
        GETextureCoordinate mBottomRightCorner;
        GERectangle mRectangle;             // on the texture, in pixels
        GETexture *mTexture;
        float mXScale;
        float mYScale;
    };

private:

    std::vector<Character> mCharacters;
    GEBitmap *mBitmap;                      // what they're drawn with
    U32 mFieldAt1c;                         // not set nor read
    U32 mFirstCharacter;
};

ASSERT_SIZE(GEFontBitmap, 0x24);

#endif
