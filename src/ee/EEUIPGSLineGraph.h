// EEUIPGSLineGraph: the graph of the statistics after a game (from RTTI): several, of which one is shown.
#ifndef EE_EEUIPGSLINEGRAPH_H
#define EE_EEUIPGSLINEGRAPH_H

#include "../common/StaticAssert.h"
#include "../lle/UILineGraph.h"

const U32 kNumStatisticsGraphs = 31;        // the first isn't used (our name)

class EEUIPGSLineGraph : public UILineGraph {
public:
    EEUIPGSLineGraph(U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness);
    virtual ~EEUIPGSLineGraph();

    virtual S32 DrawPolygons();
    virtual void FormatXValues(float value, UWideString &text);     // a whole number
    virtual void FormatYValues(float value, UWideString &text);     // a time
    virtual S32 DrawSeries(const UGraphSeries &series);
    // adds a line to a graph, with x and y the other way round
    virtual void FUN_0065eee5(const std::vector<U2DPoint<S32> > &points, U32 graph, GEColor color);
    virtual const UGraph &FUN_0065f036(U32 graph);
    virtual void FUN_0065eff0(U32 graph);                           // shows it
    virtual void FUN_0065f01b(const UGraph &graph, U32 index);

    const UGraph &GetShown() const { return mGraph; }               // (our name)
    void SetShown(const UGraph &graph) { mGraph = graph; }          // (our name)

private:
    UGraph mGraphs[kNumStatisticsGraphs];       // 230
};

ASSERT_SIZE(EEUIPGSLineGraph, 0xd58);

#endif
