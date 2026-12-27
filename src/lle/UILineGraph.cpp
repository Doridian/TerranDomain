#include "UILineGraph.h"

#include "GELine.h"
#include "GERasterizer.h"

UILineGraph::UILineGraph(U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness)
    : UIGraph(id, rectangle, form, index, borderThickness)
{
}

UILineGraph::~UILineGraph()
{
}

S32 UILineGraph::DrawPolygons()
{
    S32 result = UIGraph::DrawPolygons();

    for (U32 i = 0; i < mCopiedGraph.GetSeriesCount(); i++) {
        if (mCopiedGraph.GetSeries(i).GetIsEnabled() && mCopiedGraph.GetSeries(i).GetDataPointCount() > 1)
            result = DrawSeries(mCopiedGraph.GetSeries(i));
    }
    return result;
}

S32 UILineGraph::DrawSeries(const UGraphSeries &series)
{
    GE2DPoint start;
    GE2DPoint end;
    GELine line;
    GERectangle shown(mShownMinX, mShownMaxY, mShownMaxX, mShownMinY);
    float left = mGraphRectangle.GetLeft();
    float bottom = mGraphRectangle.GetBottom();
    U32 width = mCopiedGraph.GetMaxX() - mCopiedGraph.GetMinX();
    S32 result = keseOK;
    U32 screen;
    U32 height = mCopiedGraph.GetMaxY() - mCopiedGraph.GetMinY();

    if (width == 0)
        width = 1;
    if (height == 0)
        height = 1;

    float xScale = mGraphRectangle.GetWidth() / width;
    float yScale = mGraphRectangle.GetHeight() / height;

    line.SetColor(series.GetColor());
    for (U32 i = 1; i < series.GetDataPointCount(); i++) {
        U32 startX = series.GetDataPoint(i - 1).GetX();
        U32 startY = series.GetDataPoint(i - 1).GetY();
        U32 endX = series.GetDataPoint(i).GetX();
        U32 endY = series.GetDataPoint(i).GetY();

        start = GE2DPoint((float)startX, (float)startY);
        end = GE2DPoint((float)endX, (float)endY);
        if (startX != endX || startX > (U32)series.GetMinX()) {
            // clipping was meant to be here
            if (!shown.Contains(start) && shown.Contains(end)) {
            } else if (shown.Contains(start) && !shown.Contains(end)) {
            } else if (!shown.Contains(start) && !shown.Contains(end)) {
            }
            line.SetStartPoint(GE2DPoint((startX - mCopiedGraph.GetMinX()) * xScale + left,
                                         bottom - (startY - mCopiedGraph.GetMinY()) * yScale));
            line.SetEndPoint(GE2DPoint((endX - mCopiedGraph.GetMinX()) * xScale + left,
                                       bottom - (endY - mCopiedGraph.GetMinY()) * yScale));
            screen = GetScreenIndex();
            result = GetRasterizer()->Draw(&line, 1, screen);
        }
    }
    return result;
}

void UILineGraph::FormatXValues(float value, UWideString &text)
{
    sprintf(text, "%.2f", value);
}

void UILineGraph::FormatYValues(float value, UWideString &text)
{
    sprintf(text, "%.2f", value);
}
