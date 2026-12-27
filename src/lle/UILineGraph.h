// UILineGraph: a graph with a line for each series (lle's exports). The database makes this kind.
#ifndef LLE_UILINEGRAPH_H
#define LLE_UILINEGRAPH_H

#include "UIGraph.h"

class LLE_API UILineGraph : public UIGraph {
public:
    UILineGraph(U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness);
    virtual ~UILineGraph();

    virtual S32 DrawPolygons();
    virtual void FormatXValues(float value, UWideString &text);
    virtual void FormatYValues(float value, UWideString &text);
    virtual S32 DrawSeries(const UGraphSeries &series);
};

ASSERT_SIZE(UILineGraph, 0x230);

#endif
