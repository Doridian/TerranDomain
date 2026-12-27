#define U2DPOINT_INLINE     // the point is made in place
// EEUIPGSLineGraph: the graphs of the statistics after a game
#include "EEUIPGSLineGraph.h"

#include "EEPhysics.h"
#include "EmpireEarth.h"

EEUIPGSLineGraph::EEUIPGSLineGraph(U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness)
    : UILineGraph(id, rectangle, form, index, borderThickness)
{
}

EEUIPGSLineGraph::~EEUIPGSLineGraph()
{
}

void EEUIPGSLineGraph::FUN_0065eee5(const std::vector<U2DPoint<S32> > &points, U32 graph, GEColor color)
{
    UGraphSeries series;

    for (U32 i = 0; i < points.size(); i++) {
        series.AddDataPoint(U2DPoint<S32>(points[i].Y(), points[i].X()));
    }
    series.SetColor(color);
    mGraphs[graph].AddSeries(series);
}

S32 EEUIPGSLineGraph::DrawPolygons()
{
    return UILineGraph::DrawPolygons();
}

S32 EEUIPGSLineGraph::DrawSeries(const UGraphSeries &series)
{
    return UILineGraph::DrawSeries(series);
}

void EEUIPGSLineGraph::FormatXValues(float value, UWideString &text)
{
    sprintf(text, "%d", (S32)(value + 0.5f));
}

void EEUIPGSLineGraph::FormatYValues(float value, UWideString &text)
{
    U32 minutes;
    U32 seconds;

    if (value < 1.0f)
        value = 1.0f;
    gPhysicsThread->FUN_00546433(minutes, seconds, (U32)value);
    sprintf(text, "%d:%.2d", minutes, seconds);
}

void EEUIPGSLineGraph::FUN_0065eff0(U32 graph)
{
    mGraph = mGraphs[graph];
    SetDirty(true);
}

void EEUIPGSLineGraph::FUN_0065f01b(const UGraph &graph, U32 index)
{
    mGraphs[index] = graph;
}

const UGraph &EEUIPGSLineGraph::FUN_0065f036(U32 graph)
{
    return mGraphs[graph];
}
