#include "UIMovie.h"

#include "ErrorSystem.h"
#include "GEMovie.h"

UIMovie::UIMovie(U32 id, GEMovie *movie, const GERectangle &rectangle, UIForm *form, U32 index)
    : UIControl(kControlBitmap, id, rectangle, form, index, 0)
{
    mMovie = movie;
    mMovie->Reference();
}

UIMovie::~UIMovie()
{
    mMovie->Stop();
    mMovie->Dereference();
    mMovie = 0;
}

S32 UIMovie::CopyData()
{
    S32 result = UIControl::CopyData();
    if (mMovie->GetIsPlaying())
        SetDirty(true);
    return result;
}

S32 UIMovie::DrawPolygons()
{
    return UIControl::DrawPolygons();
}

S32 UIMovie::DrawText()
{
    mDrawCount--;

    S32 result = keseOK;
    if (mMovie != 0)
        result = mMovie->RenderFrame();
    return result;
}
