// UGraph: series of points for a graph to draw, as the statistics after a game
// do (lle's exports).
#ifndef LLE_UGRAPH_H
#define LLE_UGRAPH_H

#include "GEColor.h"
#include "U2DPoint.h"
#include "UWideString.h"
#include "../common/StaticAssert.h"

#include <vector>

// Points in the order of their x, one for each x
class LLE_API UGraphSeries {
public:
    UGraphSeries();
    ~UGraphSeries() {}

    UGraphSeries &operator=(const UGraphSeries &other);

    void AddDataPoint(const U2DPoint<S32> &point);      // replaces the last one when it has its x
    void ClearAllDataPoints();
    void RemoveDataPoint(U32 index);

    const GEColor &GetColor() const { return mColor; }
    const U2DPoint<S32> &GetDataPoint(U32 index) const;
    const U32 GetDataPointCount() const { return mDataPoints.size(); }
    const bool GetIsEnabled() const { return mIsEnabled; }
    S32 GetMinX() const { return mMinX; }
    S32 GetMaxX() const { return mMaxX; }
    S32 GetMinY() const { return mMinY; }
    S32 GetMaxY() const { return mMaxY; }

    void SetColor(const GEColor &color) { mColor = color; }
    void SetIsEnabled(bool isEnabled) { mIsEnabled = isEnabled; }

private:
    void RecomputeMinMaxValues();

    std::vector<U2DPoint<S32> > mDataPoints;
    GEColor mColor;
    S32 mMinX;
    S32 mMaxX;
    S32 mMinY;
    S32 mMaxY;
    bool mIsEnabled;
};

ASSERT_SIZE(UGraphSeries, 0x30);

class LLE_API UGraph {
public:
    UGraph();
    ~UGraph() {}

    UGraph &operator=(const UGraph &other);

    void AddSeries(const UGraphSeries &series);
    void ClearAllSeries();
    // adds to sum a series for each that both graphs have, whose values are the
    // two's together at every x that one of them has
    void CombineGraph(const UGraph &other, UGraph &sum);
    void PruneGraph();                                  // leaves one point for each x, the highest
    void RemoveSeries(U32 index);

    S32 GetMinX() const { return mMinX; }
    S32 GetMaxX() const { return mMaxX; }
    S32 GetMinY() const { return mMinY; }
    S32 GetMaxY() const { return mMaxY; }
    const UGraphSeries &GetSeries(U32 index) const;
    const U32 GetSeriesCount() const { return mSeries.size(); }
    const UWideString &GetTitle() const { return mTitle; }
    const UWideString &GetXLabel() const { return mXLabel; }
    const UWideString &GetYLabel() const { return mYLabel; }

    void SetIsSeriesEnabled(U32 index, bool isEnabled);
    void SetTitle(const UWideString &title) { mTitle = title; }
    void SetXLabel(const UWideString &label) { mXLabel = label; }
    void SetYLabel(const UWideString &label) { mYLabel = label; }

private:
    void RecomputeMinMaxValues();

    std::vector<UGraphSeries> mSeries;
    UWideString mTitle;
    UWideString mXLabel;
    UWideString mYLabel;
    S32 mMinX;
    S32 mMaxX;
    S32 mMinY;
    S32 mMaxY;
};

ASSERT_SIZE(UGraph, 0x5c);

#endif
