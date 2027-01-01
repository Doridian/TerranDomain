#include "UIGraph.h"

#include "GELine.h"
#include "GERasterizer.h"
#include "UIForm.h"
#include "UMath.h"

static const float kZoomIncrement = 1.0f;
static const float kGreatestZoom = 4.0f;
static const float kMargin = 5.0f;
static const float kLineOpacity = 0.25f;

static inline float Ceil(float value) { return (KEPT)UMCeil(value); }

UIGraph::UIGraph(U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness)
    : UIControl(kControlGraph, id, rectangle, form, index, borderThickness), mTimer(2000, kTimeMilliseconds, false)
{
    mTitleText = 0;
    mCopiedTitleText = 0;
    mXAxisText = 0;
    mCopiedXAxisText = 0;
    mYAxisText = 0;
    mCopiedYAxisText = 0;
    mGridText = 0;
    mGraphRectangle = rectangle;
    mCopiedGraphRectangle = rectangle;
    mLineOpacity = kLineOpacity;
    mCopiedLineOpacity = kLineOpacity;
    mZoomScale = 1.0f;
    mCopiedZoomScale = 1.0f;
    mZoomIncrement = kZoomIncrement;
    mGridDivisionsX = 15;
    mGridDivisionsY = 10;
    mShownMinX = 0;
    mShownMaxX = 10;
    mShownMinY = 0;
    mShownMaxY = 10;
    mDrawsGrid = true;
    mCopiedDrawsGrid = true;
    mLabelsGrid = true;
    mCopiedLabelsGrid = true;
    mLabelsXAxis = true;
    mCopiedLabelsXAxis = true;
    mLabelsYAxis = true;
    mCopiedLabelsYAxis = true;
    mLabelsGraph = true;
    mCopiedLabelsGraph = true;
}

UIGraph::~UIGraph()
{
    if (mTitleText != 0) {
        delete mTitleText;
        delete mCopiedTitleText;
    }
    if (mXAxisText != 0) {
        delete mXAxisText;
        delete mCopiedXAxisText;
    }
    if (mYAxisText != 0) {
        delete mYAxisText;
        delete mCopiedYAxisText;
    }
    delete mGridText;
}

S32 UIGraph::CopyData()
{
    UWideString text;
    float gridHeight = 0.0f;
    float gridWidth = 0.0f;
    float centerX;
    float centerY;
    float width;
    float height;

    mGraphRectangle = mRectangle;
    centerX = mGraphRectangle.GetWidth() * 0.5f + mGraphRectangle.GetLeft();
    centerY = mGraphRectangle.GetHeight() * 0.5f + mGraphRectangle.GetTop();
    if (mLabelsGraph && mTitleText != 0) {
        mTitleText->SetText(mGraph.GetTitle());
        width = mTitleText->GetTextExtent().GetWidth();
        height = mTitleText->GetTextExtent().GetHeight();
        mTitleRectangle.SetLeft(centerX - width * 0.5f);
        mTitleRectangle.SetRight(mTitleRectangle.GetLeft() + width);
        mTitleRectangle.SetTop(mGraphRectangle.GetTop() + kMargin);
        mTitleRectangle.SetBottom(mTitleRectangle.GetTop() + height);
    } else {
        mTitleRectangle.SetTop(0.0f);
        mTitleRectangle.SetLeft(0.0f);
        mTitleRectangle.SetBottom(0.0f);
        mTitleRectangle.SetRight(0.0f);
    }
    if (mLabelsGrid && mGridText != 0) {
        FormatXValues((KEPT)mShownMaxX, text);
        mGridText->SetText(text);
        gridHeight = mGridText->GetTextExtent().GetHeight();
        FormatYValues((KEPT)mShownMaxY, text);
        mGridText->SetText(text);
        gridWidth = mGridText->GetTextExtent().GetWidth() + kMargin * 2;
    }
    if (mLabelsYAxis && mYAxisText != 0) {
        mYAxisText->SetText(mGraph.GetYLabel());
        width = mYAxisText->GetTextExtent().GetWidth();
        height = mYAxisText->GetTextExtent().GetHeight();
        mYAxisRectangle.SetLeft(mGraphRectangle.GetLeft() + kMargin);
        mYAxisRectangle.SetRight(mYAxisRectangle.GetLeft() + width);
        mYAxisRectangle.SetTop(centerY - height * 0.5f);
        mYAxisRectangle.SetBottom(mYAxisRectangle.GetTop() + height);
    } else {
        mYAxisRectangle.SetTop(0.0f);
        mYAxisRectangle.SetLeft(0.0f);
        mYAxisRectangle.SetBottom(0.0f);
        mYAxisRectangle.SetRight(0.0f);
    }
    if (mLabelsXAxis && mXAxisText != 0) {
        mXAxisText->SetText(mGraph.GetXLabel());
        width = mXAxisText->GetTextExtent().GetWidth();
        height = mXAxisText->GetTextExtent().GetHeight();
        mXAxisRectangle.SetLeft(centerX - width * 0.5f);
        mXAxisRectangle.SetRight(mXAxisRectangle.GetLeft() + width);
        mXAxisRectangle.SetBottom(mGraphRectangle.GetBottom() - kMargin);
        mXAxisRectangle.SetTop(mXAxisRectangle.GetBottom() - height);
    } else {
        mXAxisRectangle.SetTop(0.0f);
        mXAxisRectangle.SetLeft(0.0f);
        mXAxisRectangle.SetBottom(0.0f);
        mXAxisRectangle.SetRight(0.0f);
    }
    mGridColor = mTitleText->GetFgColor();
    mGraphRectangle.SetLeft(mRectangle.GetLeft() + (mYAxisRectangle.GetWidth() + kMargin * 2 + gridWidth));
    mGraphRectangle.SetRight(mRectangle.GetRight() - (kMargin * 2 + gridWidth));
    mGraphRectangle.SetTop(mRectangle.GetTop() + (mTitleRectangle.GetHeight() + kMargin * 2));
    mGraphRectangle.SetBottom(mRectangle.GetBottom() - (mXAxisRectangle.GetHeight() + kMargin * 2 + gridHeight));
    SetBgRectangle(mGraphRectangle);
    if (UMFloor(mZoomScale) == 1) {
        mShownMaxX = mGraph.GetMaxX();
        mShownMaxY = mGraph.GetMaxY();
        mShownMinX = mGraph.GetMinX();
        mShownMinY = mGraph.GetMinY();
    }
    *mCopiedTitleText = *mTitleText;
    *mCopiedXAxisText = *mXAxisText;
    *mCopiedYAxisText = *mYAxisText;
    mCopiedGraph = mGraph;
    mCopiedGraphRectangle = mGraphRectangle;
    mCopiedZoomScale = mZoomScale;
    mCopiedLineOpacity = mLineOpacity;
    mCopiedDrawsGrid = mDrawsGrid;
    mCopiedLabelsGrid = mLabelsGrid;
    mCopiedLabelsXAxis = mLabelsXAxis;
    mCopiedLabelsYAxis = mLabelsYAxis;
    mCopiedLabelsGraph = mLabelsGraph;
    return UIControl::CopyData();
}

S32 UIGraph::DrawXAxisText()
{
    mCopiedXAxisText->SetLocation(mXAxisRectangle.GetTopLeft());
    return GetForm()->DrawClippedText(mXAxisRectangle, mCopiedXAxisText, this);
}

S32 UIGraph::DrawYAxisText()
{
    mCopiedYAxisText->SetLocation(mYAxisRectangle.GetTopLeft());
    return GetForm()->DrawClippedText(mYAxisRectangle, mCopiedYAxisText, this);
}

S32 UIGraph::DrawGridText()
{
    GERectangle rectangle;
    UWideString text;
    float shown;
    const S32 &ok = keseOK;
    S32 result = ok;
    S32 unused = ok;            // it moves a register further down (docs/DECOMPILING.md)
    U32 i;

    float step = mCopiedGraphRectangle.GetWidth() / Ceil(mGridDivisionsX / mCopiedZoomScale);
    float valueStep = (mShownMaxX - mShownMinX) / (mGridDivisionsX / mCopiedZoomScale);
    float value = 0.0f;
    for (i = 0; (KEPT)i <= Ceil(mGridDivisionsX / mCopiedZoomScale); i++) {
        shown = mShownMinX + value > mShownMaxX ? mShownMaxX : mShownMinX + value;
        value += valueStep;
#ifdef PORT
        FormatXValues(shown, text);
#else
        FormatYValues(shown, text);
#endif
        mGridText->SetText(text);
        rectangle = GERectangle(GE2DPoint(i * step + mCopiedGraphRectangle.GetLeft(), mCopiedGraphRectangle.GetBottom()),
                                mGridText->GetTextExtent().GetWidth(), mGridText->GetTextExtent().GetHeight());
        mGridText->SetLocation(rectangle.GetTopLeft());
        result = GetForm()->DrawClippedText(rectangle, mGridText, this);
    }

    step = mCopiedGraphRectangle.GetHeight() / Ceil(mGridDivisionsY / mCopiedZoomScale);
    valueStep = (mShownMaxY - mShownMinY) / (mGridDivisionsY / mCopiedZoomScale);
    value = 0.0f;
    for (i = 0; (KEPT)i < Ceil(mGridDivisionsY / mCopiedZoomScale); i++) {
        shown = mShownMaxY - value;
        if (shown > mShownMaxY)
            shown = mShownMaxY;
        value += valueStep;
        FormatXValues(shown, text);
        mGridText->SetText(text);
        rectangle = GERectangle(mCopiedGraphRectangle.GetLeft() - mGridText->GetTextExtent().GetWidth(),
                                i * step + mCopiedGraphRectangle.GetTop(), mCopiedGraphRectangle.GetLeft(),
                                mGridText->GetTextExtent().GetHeight() + mCopiedGraphRectangle.GetTop() + i * step);
        mGridText->SetLocation(rectangle.GetTopLeft());
        result = GetForm()->DrawClippedText(rectangle, mGridText, this);
    }
    return result;
}

S32 UIGraph::DrawTitleText()
{
    mCopiedTitleText->SetLocation(mTitleRectangle.GetTopLeft());
    return GetForm()->DrawClippedText(mTitleRectangle, mCopiedTitleText, this);
}

S32 UIGraph::DrawPolygons()
{
    GELine line;
    U32 thickness = GetBorderThickness();
    S32 result = UIControl::DrawPolygons();
    float step;
    U32 x;
    U32 y;
    U32 screen;

    if (thickness > 1)
        result = DrawBorder(mCopiedGraphRectangle, thickness - 1);
    if (mCopiedDrawsGrid) {
        line.SetColor(mGridColor);
        line.SetOpacity(mCopiedLineOpacity);
        step = mCopiedGraphRectangle.GetWidth() / Ceil(mGridDivisionsX / mCopiedZoomScale);
        for (x = 0; (KEPT)x <= Ceil(mGridDivisionsX / mCopiedZoomScale); x++) {
            line.SetStartPoint(GE2DPoint(mCopiedGraphRectangle.GetLeft() + x * step, mCopiedGraphRectangle.GetTop()));
            line.SetEndPoint(GE2DPoint(mCopiedGraphRectangle.GetLeft() + x * step, mCopiedGraphRectangle.GetBottom()));
            screen = GetScreenIndex();
            result = GetRasterizer()->Draw(&line, 1, screen);
        }
        step = mCopiedGraphRectangle.GetHeight() / Ceil(mGridDivisionsY / mCopiedZoomScale);
        for (y = 0; (KEPT)y <= Ceil(mGridDivisionsY / mCopiedZoomScale); y++) {
            line.SetStartPoint(GE2DPoint(mCopiedGraphRectangle.GetLeft(), mCopiedGraphRectangle.GetTop() + y * step));
            line.SetEndPoint(GE2DPoint(mCopiedGraphRectangle.GetRight(), mCopiedGraphRectangle.GetTop() + y * step));
            screen = GetScreenIndex();
            result = GetRasterizer()->Draw(&line, 1, screen);
        }
    }
    return result;
}

S32 UIGraph::DrawText()
{
    mDrawCount--;

    S32 result = keseOK;
    if (mCopiedLabelsGraph)
        result = DrawTitleText();
    if (mCopiedLabelsXAxis)
        result = DrawXAxisText();
    if (mCopiedLabelsYAxis)
        result = DrawYAxisText();
    if (mCopiedLabelsGrid)
        result = DrawGridText();
    return result;
}

void UIGraph::SetFont(GEFont *font)
{
    if (mTitleText == 0) {
        mTitleText = new GEText(font);
        mCopiedTitleText = new GEText(font);
    } else {
        mTitleText->SetFont(font);
        mCopiedTitleText->SetFont(font);
    }
    if (mXAxisText == 0) {
        mXAxisText = new GEText(font);
        mCopiedXAxisText = new GEText(font);
    } else {
        mXAxisText->SetFont(font);
        mCopiedXAxisText->SetFont(font);
    }
    if (mYAxisText == 0) {
        mYAxisText = new GEText(font);
        mCopiedYAxisText = new GEText(font);
    } else {
        mYAxisText->SetFont(font);
        mCopiedYAxisText->SetFont(font);
    }
    if (mGridText == 0)
        mGridText = new GEText(font);
    else
        mGridText->SetFont(font);
    SetDirty(true);
}

void UIGraph::SetFontColor(const GEColor &color)
{
    mTitleText->SetIsTransparent(true);
    mTitleText->SetFgColor(color);
    mXAxisText->SetIsTransparent(true);
    mXAxisText->SetFgColor(color);
    mYAxisText->SetIsTransparent(true);
    mYAxisText->SetFgColor(color);
    mGridText->SetIsTransparent(true);
    mGridText->SetFgColor(color);
}

void UIGraph::TabbedTo()
{
    SetDirty(true);
}

void UIGraph::TabbedFrom()
{
    ReleaseCapturedMouse();
    ReleaseCapturedKeyboard();
    SetDirty(true);
}

void UIGraph::ZoomIn(const GE2DPoint &location)
{
    mZoomScale += mZoomIncrement;
    mZoomLocation = location;
    if (mZoomScale > kGreatestZoom)
        mZoomScale = kGreatestZoom;
    mShownMaxX = UMFloor(mGraph.GetMaxX() / mZoomScale);
    mShownMaxY = UMFloor(mGraph.GetMaxY() / mZoomScale);
    mShownMinX = UMFloor(mGraph.GetMinX() / mZoomScale);
    mShownMinY = UMFloor(mGraph.GetMinY() / mZoomScale);
    SetDirty(true);
}

void UIGraph::ZoomOut()
{
    mZoomScale -= mZoomIncrement;
    if (mZoomScale < 1.0f)
        mZoomScale = 1.0f;
    mShownMaxX = UMFloor(mGraph.GetMaxX() / mZoomScale);
    mShownMaxY = UMFloor(mGraph.GetMaxY() / mZoomScale);
    mShownMinX = UMFloor(mGraph.GetMinX() / mZoomScale);
    mShownMinY = UMFloor(mGraph.GetMinY() / mZoomScale);
    SetDirty(true);
}
