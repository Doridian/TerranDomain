#include "UIBitmap.h"

#include "ErrorSystem.h"
#include "GERasterizer.h"

UIBitmap::UIBitmap(U32 id, GEBitmap *bitmap, const GERectangle &rectangle, UIForm *form, U32 index)
    : UIControl(kControlBitmap, id, rectangle, form, index, 0)
{
    mBitmap = bitmap;
    if (mBitmap != 0)
        mBitmap->Reference();
    mCopiedBitmap = 0;
}

UIBitmap::~UIBitmap()
{
    if (mBitmap != 0)
        mBitmap->Dereference();
    if (mCopiedBitmap != 0)
        mCopiedBitmap->Dereference();
}

S32 UIBitmap::CopyData()
{
    S32 result = UIControl::CopyData();
    if (mCopiedBitmap != 0)
        mCopiedBitmap->Dereference();
    if (mBitmap != 0) {
        mCopiedBitmap = mBitmap;
        mCopiedLocation = GE2DPoint(mRectangle.GetLeft(), mRectangle.GetTop());
    } else {
        mCopiedBitmap = 0;
    }
    if (mCopiedBitmap != 0)
        mCopiedBitmap->Reference();
    return result;
}

S32 UIBitmap::DrawPolygons()
{
    S32 result = UIControl::DrawPolygons();
    if (mCopiedBitmap != 0) {
        mCopiedBitmap->SetLocation(mCopiedLocation);
        result = GetRasterizer()->Draw(mCopiedBitmap, GetScreenIndex());
    }
    return result;
}

S32 UIBitmap::DrawText()
{
    mDrawCount--;
    return keseOK;
}
