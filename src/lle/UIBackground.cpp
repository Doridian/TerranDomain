#include "UIBackground.h"

#include "GERasterizer.h"
#include "GEWindow.h"
#include "UIForm.h"
#include "UIManager.h"

UIBackground::UIBackground(U32 id, const UILayoutUtility &layout, UIForm *form, U32 drawPriority, bool isVisible)
{
    mID = id;
    mLayout = layout;
    mForm = form;
    mDrawPriority = drawPriority;
    mIsVisible = isVisible;
    form->AddBackground(this);
}

UIBackground::~UIBackground()
{
}

void UIBackground::Close()
{
    UnloadBackground();
}

void UIBackground::Open()
{
    GERectangle screen;
    GEWindow *window = mForm->GetManager()->GetRasterizer()->GetWindow(mForm->GetManager()->GetScreen());
    KEPT offset = mForm->GetUseExclusiveCoords() ? 0.0f : 1.0f;

    screen.SetLeft(0.0f);
    screen.SetTop(0.0f);
    screen.SetRight(window->GetWidth() - offset);
    screen.SetBottom(window->GetHeight() - offset);
#ifdef PORT
    mLayout.CalculateRectangle(screen, mRectangle, mForm->GetUseExclusiveCoords(), mForm->mIsAtSides, true);
#else
    mLayout.CalculateRectangle(screen, mRectangle, mForm->GetUseExclusiveCoords());
#endif
    LoadBackground();
}

void UIBackground::RelayoutBackground()
{
    GERectangle screen;
    GEWindow *window = mForm->GetManager()->GetRasterizer()->GetWindow(mForm->GetManager()->GetScreen());

    screen.SetLeft(0.0f);
    screen.SetTop(0.0f);
    screen.SetRight(window->GetWidth() - 1.0f);
    screen.SetBottom(window->GetHeight() - 1.0f);
#ifdef PORT
    mLayout.CalculateRectangle(screen, mRectangle, mForm->GetUseExclusiveCoords(), mForm->mIsAtSides, true);
#else
    mLayout.CalculateRectangle(screen, mRectangle, mForm->GetUseExclusiveCoords());
#endif
}

void UIBackground::SetRectangle(const GERectangle &rectangle)
{
    bool isShown = mIsVisible && mForm == mForm->GetManager()->GetCurrentForm();

    mForm->LockDrawBackground();
    if (isShown) {
        mForm->RedrawIntersectControls(mRectangle);
        mForm->GetManager()->AddDirtyRectangle(mRectangle, mForm);
    }
    mRectangle = rectangle;
    if (isShown) {
        mForm->RedrawIntersectControls(mRectangle);
        mForm->GetManager()->AddDirtyRectangle(mRectangle, mForm);
    }
    mForm->UnlockDrawBackground();
}

void UIBackground::SetVisibility(bool isVisible)
{
    if (isVisible != mIsVisible) {
        mForm->LockDrawBackground();
        mIsVisible = isVisible;
        mForm->RedrawIntersectControls(mRectangle);
        mForm->GetManager()->AddDirtyRectangle(mRectangle, mForm);
        mForm->UnlockDrawBackground();
    }
}
