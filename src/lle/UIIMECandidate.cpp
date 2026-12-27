#include "UIIMECandidate.h"

#include "ErrorSystem.h"
#include "GELine.h"
#include "GERasterizer.h"
#include "GEText.h"
#include "GEWindow.h"
#include "UIControl.h"
#include "UIForm.h"
#include "UIManager.h"
#include "UMath.h"

#include <windows.h>
#include <imm.h>
#include <mbstring.h>

UIIMECandidate::UIIMECandidate(UIManager *manager, float heightFactor, float widthFactor, GEFont *font)
{
    mManager = manager;
    mHeightFactor = heightFactor;
    mWidthFactor = widthFactor;
    mText = new GEText(font);
    mText->SetIsTransparent(true);
    mCopiedText = new GEText(font);
    mSelection.SetColor(GEColor(0.0f, 0.0f, 1.0f));
    mBackground.SetColor(GEColor(0.0f, 0.0f, 0.0f));
}

UIIMECandidate::~UIIMECandidate()
{
    delete mText;
    delete mCopiedText;
}

void UIIMECandidate::CloseCandidateWindow()
{
    mManager->AddDirtyRectangle(mRectangle, mManager->GetCurrentForm());
    mManager->GetCurrentForm()->RedrawIntersectControls(mRectangle);
}

S32 UIIMECandidate::CopyData()
{
    mCopiedStrings = mStrings;
    *mCopiedText = *mText;
    mCopiedRectangle = mRectangle;
    mCopiedSelected = mSelected;
    return keseOK;
}

S32 UIIMECandidate::DrawPolygons()
{
    GELine line;
    GEColor dark;
    GEColor light;
    GERectangle selected;
    U32 lineHeight = mCopiedText->GetFont()->GetHeight();
    S32 result;
    U32 i;

    mBackground.SetRectangle(mCopiedRectangle);
    result = mManager->GetRasterizer()->Draw(&mBackground, mManager->GetScreen());
    if (mCopiedSelected >= 0) {
        selected.SetLeft(mCopiedRectangle.GetLeft() + 2.0f);
        selected.SetRight(mCopiedRectangle.GetRight() - 2.0f);
        selected.SetTop(mCopiedRectangle.GetTop() + mCopiedSelected * lineHeight);
        selected.SetBottom(selected.GetTop() + lineHeight);
        selected.And(mCopiedRectangle);
        mSelection.SetRectangle(selected);
        result = mManager->GetRasterizer()->Draw(&mSelection, mManager->GetScreen());
    }
    UIControl::GetBorderColors(dark, light);
    for (i = 0; i < 2; i++) {
        line.SetColor(dark);
        line.SetStartPoint(GE2DPoint(mCopiedRectangle.GetLeft(), mCopiedRectangle.GetTop() + i));
        line.SetEndPoint(GE2DPoint(mCopiedRectangle.GetRight() + 1.0f - i, mCopiedRectangle.GetTop() + i));
        result = mManager->GetRasterizer()->Draw(&line, 1, mManager->GetScreen());
    }
    for (i = 0; i < 2; i++) {
        line.SetColor(light);
        line.SetStartPoint(GE2DPoint(mCopiedRectangle.GetLeft() + i, mCopiedRectangle.GetBottom() - i));
        line.SetEndPoint(GE2DPoint(mCopiedRectangle.GetRight() + 1.0f, mCopiedRectangle.GetBottom() - i));
        result = mManager->GetRasterizer()->Draw(&line, 1, mManager->GetScreen());
    }
    for (i = 0; i < 2; i++) {
        line.SetColor(dark);
        line.SetStartPoint(GE2DPoint(mCopiedRectangle.GetLeft() + i, mCopiedRectangle.GetTop()));
        line.SetEndPoint(GE2DPoint(mCopiedRectangle.GetLeft() + i, mCopiedRectangle.GetBottom() + 1.0f - i));
        result = mManager->GetRasterizer()->Draw(&line, 1, mManager->GetScreen());
    }
    for (i = 0; i < 2; i++) {
        line.SetColor(light);
        line.SetStartPoint(GE2DPoint(mCopiedRectangle.GetRight() - i, mCopiedRectangle.GetTop() + i));
        line.SetEndPoint(GE2DPoint(mCopiedRectangle.GetRight() - i, mCopiedRectangle.GetBottom() + 1.0f));
        result = mManager->GetRasterizer()->Draw(&line, 1, mManager->GetScreen());
    }
    return result;
}

S32 UIIMECandidate::DrawText()
{
    GERectangle rectangle;
    U32 lineHeight = mCopiedText->GetFont()->GetHeight();

    rectangle.SetLeft(mCopiedRectangle.GetLeft() + 2.0f);
    rectangle.SetRight(mCopiedRectangle.GetRight() - 2.0f);
    for (U32 i = 0; i < mCopiedStrings.size(); i++) {
        rectangle.SetTop(mCopiedRectangle.GetTop() + i * lineHeight + 2.0f);
        rectangle.SetBottom(rectangle.GetTop() + lineHeight + 2.0f);
        mCopiedText->SetLocation(rectangle.GetTopLeft());
        mCopiedText->SetText(mCopiedStrings[i]);
        mManager->GetRasterizer()->Draw(mCopiedText, rectangle, 
                                        mManager->GetRasterizer()->GetSecondarySurface(mManager->GetScreen()));
    }
    return keseOK;
}

S32 UIIMECandidate::MouseLButtonDown(const GE2DPoint &)
{
    return keseOK;
}

S32 UIIMECandidate::MouseLButtonUp(const GE2DPoint &)
{
    return keseOK;
}

void UIIMECandidate::OpenCandidateWindow(const GERectangle &screen, const GERectangle &control)
{
    GEWindow *window = mManager->GetRasterizer()->GetWindow(mManager->GetScreen());
    S32 lines = UMFloor(mRectangle.GetHeight() / mText->GetFont()->GetHeight());

    mRectangle.SetLeft(control.GetLeft());
    mRectangle.SetTop(control.GetBottom() + 1.0f);
    mRectangle.SetRight(screen.GetWidth() * mWidthFactor + control.GetLeft());
    mRectangle.SetBottom(screen.GetHeight() * mHeightFactor + control.GetTop());
    if (!screen.Contains(mRectangle)) {
        if (mRectangle.GetLeft() < screen.GetLeft()) {
            mRectangle.SetLeft(screen.GetLeft());
            mRectangle.SetRight(screen.GetWidth() * mWidthFactor + screen.GetLeft());
        } else if (mRectangle.GetRight() > screen.GetRight()) {
            mRectangle.SetRight(screen.GetRight());
            mRectangle.SetLeft(screen.GetRight() - screen.GetWidth() * mWidthFactor);
        }
        if (mRectangle.GetBottom() > screen.GetBottom()) {
            mRectangle.SetTop(control.GetTop() - screen.GetHeight() * mHeightFactor - 1.0f);
            mRectangle.SetBottom(control.GetTop() - 1.0f);
        }
        mRectangle.And(screen);
    }

    HIMC context = ImmGetContext(window->GetOSRepresentation());
    if (context != 0) {
        ImmNotifyIME(context, NI_SETCANDIDATE_PAGESIZE, 0, lines);
        ImmReleaseContext(window->GetOSRepresentation(), context);
    }
}

void UIIMECandidate::SetCandidateList(const UIIMECandidateList &candidates, float left)
{
    UWideString number;
    UWideString candidate;
    UWideString line;
    GEWindow *window = mManager->GetRasterizer()->GetWindow(mManager->GetScreen());
    U32 width = 0;
    S32 lines = UMFloor(mRectangle.GetHeight() / mText->GetFont()->GetHeight());
    const char *text;
    U32 first;
    U32 length;
    U32 i;

    mStrings.clear();
    text = (const char *)&candidates + candidates.mOffset[0];
    first = candidates.mSelection / lines * lines;
    for (i = 0; i < first; i++)
        text = (const char *)_mbsninc((const unsigned char *)text, _mbslen((const unsigned char *)text)) + 1;
    for (; i < candidates.mCount && i < first + lines; i++) {
        sprintf(number, "%2d: ", i + 1);
        length = _mbslen((const unsigned char *)text);
        candidate.CopyString(text, length);
        line = number + candidate;
        mText->SetText(line);
        if (width < mText->GetTextExtent().GetWidth())
            width = UMFloor(mText->GetTextExtent().GetWidth() + 4.0f);
        mStrings.push_back(line);
        text = (const char *)_mbsninc((const unsigned char *)text, length) + 1;
    }
    if (width > window->GetWidth())
        width = window->GetWidth();
    if (left + width > window->GetWidth())
        left = (float)window->GetWidth() - width;
    mManager->AddDirtyRectangle(mRectangle, mManager->GetCurrentForm());
    mManager->GetCurrentForm()->RedrawIntersectControls(mRectangle);
    mRectangle.SetLeft(left);
    mRectangle.SetRight(left + width);
    mSelected = candidates.mSelection - first;
}
