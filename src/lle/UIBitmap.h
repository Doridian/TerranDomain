// UIBitmap: a picture (lle's exports).
#ifndef LLE_UIBITMAP_H
#define LLE_UIBITMAP_H

#include "GEBitmap.h"
#include "UIControl.h"

class LLE_API UIBitmap : public UIControl {
public:
    UIBitmap(U32 id, GEBitmap *bitmap, const GERectangle &rectangle, UIForm *form, U32 index);
    virtual ~UIBitmap();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

protected:
    virtual S32 MouseLButtonDown() { return 0; }
    virtual S32 MouseLButtonUp() { return 0; }
    virtual S32 MouseMove(const GE2DPoint &) { return 0; }
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif

    GEBitmap *GetBitmap() const { return mBitmap; }
    void SetBitmap(GEBitmap *bitmap)            // not 0
    {
        if (mBitmap != 0)
            mBitmap->Dereference();
        mBitmap = bitmap;
        mBitmap->Reference();
        SetDirty(true);
    }

private:
    GE2DPoint mCopiedLocation;
    GEBitmap *mBitmap;                          // or 0
    GEBitmap *mCopiedBitmap;
};

ASSERT_SIZE(UIBitmap, 0xb0);

#endif
