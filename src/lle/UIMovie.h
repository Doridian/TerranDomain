// UIMovie: a movie on a form (lle's exports). Movies draw themselves onto the
// surface, with the texts.
#ifndef LLE_UIMOVIE_H
#define LLE_UIMOVIE_H

#include "UIControl.h"

class GEMovie;

class LLE_API UIMovie : public UIControl {
public:
    UIMovie(U32 id, GEMovie *movie, const GERectangle &rectangle, UIForm *form, U32 index);
    virtual ~UIMovie();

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

private:
    GEMovie *mMovie;
};

ASSERT_SIZE(UIMovie, 0xa4);

#endif
