#include "UGraph.h"

#include <algorithm>
#include <limits.h>

// By x, then by y. Its name is from its RTTI.
class UUGraphSeriesDataPointSorter {
public:
    virtual ~UUGraphSeriesDataPointSorter() {}

    bool operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const
    {
        if (left.GetX() == right.GetX())
            return left.GetY() < right.GetY();
        return left.GetX() < right.GetX();
    }
};

UGraphSeries::UGraphSeries()
{
    ClearAllDataPoints();
    mColor = GEColor(1.0f, 1.0f, 1.0f);
    mIsEnabled = true;
}

void UGraphSeries::AddDataPoint(const U2DPoint<S32> &point)
{
    if (GetDataPointCount() > 0 && mDataPoints.back().GetX() == point.GetX())
        mDataPoints.pop_back();
    mDataPoints.push_back(point);
    std::sort(mDataPoints.begin(), mDataPoints.end(), UUGraphSeriesDataPointSorter());
    RecomputeMinMaxValues();
}

void UGraphSeries::ClearAllDataPoints()
{
    mDataPoints.clear();
    mMinX = INT_MAX;
    mMinY = INT_MAX;
    mMaxX = INT_MIN;
    mMaxY = INT_MIN;
}

const U2DPoint<S32> &UGraphSeries::GetDataPoint(U32 index) const
{
    return mDataPoints[index];
}

void UGraphSeries::RemoveDataPoint(U32 index)
{
    mDataPoints.erase(mDataPoints.begin() + index);
}

void UGraphSeries::RecomputeMinMaxValues()
{
    mMinX = INT_MAX;
    mMinY = INT_MAX;
    mMaxX = INT_MIN;
    mMaxY = INT_MIN;
    for (std::vector<U2DPoint<S32> >::iterator it = mDataPoints.begin(); it != mDataPoints.end(); ++it) {
        if (it->GetX() < mMinX)
            mMinX = it->GetX();
        if (it->GetX() > mMaxX)
            mMaxX = it->GetX();
        if (it->GetY() < mMinY)
            mMinY = it->GetY();
        if (it->GetY() > mMaxY)
            mMaxY = it->GetY();
    }
}

UGraphSeries &UGraphSeries::operator=(const UGraphSeries &other)
{
    if (&other != this) {
        ClearAllDataPoints();
        mDataPoints.resize(other.mDataPoints.size());
        for (S32 i = other.mDataPoints.size() - 1; i >= 0; i--)
            mDataPoints[i] = other.mDataPoints[i];
        mColor = other.mColor;
        mMaxX = other.mMaxX;
        mMaxY = other.mMaxY;
        mMinX = other.mMinX;
        mMinY = other.mMinY;
        mIsEnabled = other.mIsEnabled;
    }
    return *this;
}

UGraph::UGraph()
{
    ClearAllSeries();
    mXLabel = "";
    mYLabel = "";
    mTitle = "";
}

void UGraph::AddSeries(const UGraphSeries &series)
{
    mSeries.push_back(series);
    if (series.GetMinX() < mMinX)
        mMinX = series.GetMinX();
    if (series.GetMaxX() > mMaxX)
        mMaxX = series.GetMaxX();
    if (series.GetMinY() < mMinY)
        mMinY = series.GetMinY();
    if (series.GetMaxY() > mMaxY)
        mMaxY = series.GetMaxY();
}

void UGraph::ClearAllSeries()
{
    mSeries.clear();
    mMinX = INT_MAX;
    mMinY = INT_MAX;
    mMaxX = INT_MIN;
    mMaxY = INT_MIN;
}

// What a series has at x. It finds the last point that isn't after x, then
// gives the next one's value all the same (docs/BUGS.md). (Our name.)
static bool GetValueAt(const UGraphSeries &series, S32 x, S32 &value)
{
    U2DPoint<S32> point;
    U2DPoint<S32> next;
    bool isFound = false;

    if (series.GetDataPointCount() > 0 && x >= series.GetMinX()) {
        for (U32 i = 0; i < series.GetDataPointCount(); i++) {
            point = series.GetDataPoint(i);
            if (i + 1 < series.GetDataPointCount())
                next = series.GetDataPoint(i + 1);
            else
                next = point;
            if (x >= point.GetX() && x < next.GetX()) {
                value = point.GetY();
                break;
            }
        }
#ifdef PORT
        if (x >= next.GetX() || series.GetDataPointCount() == 1)
            value = next.GetY();        // after the last
        isFound = true;
#else
        value = next.GetY();
        isFound = true;
#endif
    }
    return isFound;
}

void UGraph::CombineGraph(const UGraph &other, UGraph &sum)
{
    U2DPoint<S32> point;
    UGraphSeries places;        // a point for each x of the two
    UGraphSeries series;
    U32 seriesCount = GetSeriesCount() < other.GetSeriesCount() ? GetSeriesCount() : other.GetSeriesCount();

    for (U32 i = 0; i < seriesCount; i++) {
        U32 j;
        U32 k;
        S32 value;
        S32 otherValue;

        places.ClearAllDataPoints();
        series.ClearAllDataPoints();
        for (j = 0; j < GetSeries(i).GetDataPointCount(); j++) {
            point = GetSeries(i).GetDataPoint(j);
            bool isFound = false;
            for (k = 0; k < places.GetDataPointCount(); k++)
                if (places.GetDataPoint(k).GetX() == point.GetX()) {
                    isFound = true;
                    break;
                }
            if (!isFound)
                places.AddDataPoint(point);
        }
        for (j = 0; j < other.GetSeries(i).GetDataPointCount(); j++) {
            point = other.GetSeries(i).GetDataPoint(j);
            bool isFound = false;
            for (k = 0; k < places.GetDataPointCount(); k++)
                if (places.GetDataPoint(k).GetX() == point.GetX()) {
                    isFound = true;
                    break;
                }
            if (!isFound)
                places.AddDataPoint(point);
        }
        for (j = 0; j < places.GetDataPointCount(); j++) {
            point = places.GetDataPoint(j);
            if (!GetValueAt(GetSeries(i), point.GetX(), value))
                value = 0;
            if (!GetValueAt(other.GetSeries(i), point.GetX(), otherValue))
                otherValue = 0;
            point.SetY(value + otherValue);
            series.AddDataPoint(point);
        }
        sum.AddSeries(series);
    }
    sum.RecomputeMinMaxValues();
}

const UGraphSeries &UGraph::GetSeries(U32 index) const
{
    return mSeries[index];
}

void UGraph::PruneGraph()
{
    UGraph pruned;
    UGraphSeries series;
    U2DPoint<S32> point;
    std::vector<S32> places;

    pruned = *this;
    pruned.ClearAllSeries();
    for (U32 i = 0; i < GetSeriesCount(); i++) {
        series = GetSeries(i);
        series.ClearAllDataPoints();
        places.clear();
        for (U32 j = 0; j < GetSeries(i).GetDataPointCount(); j++) {
            point = GetSeries(i).GetDataPoint(j);
            std::vector<S32>::iterator it = std::find(places.begin(), places.end(), point.GetX());
            if (it == places.end()) {
                for (U32 k = 0; k < GetSeries(i).GetDataPointCount(); k++)
                    if (point.GetX() == GetSeries(i).GetDataPoint(k).GetX()
                        && point.GetY() < GetSeries(i).GetDataPoint(k).GetY())
                        point = GetSeries(i).GetDataPoint(k);
                places.push_back(point.GetX());
                series.AddDataPoint(point);
            }
        }
        pruned.AddSeries(series);
    }
    *this = pruned;
    RecomputeMinMaxValues();
}

void UGraph::RemoveSeries(U32 index)
{
    mSeries.erase(mSeries.begin() + index);
}

void UGraph::SetIsSeriesEnabled(U32 index, bool isEnabled)
{
    mSeries[index].SetIsEnabled(isEnabled);
}

void UGraph::RecomputeMinMaxValues()
{
    mMinX = INT_MAX;
    mMinY = INT_MAX;
    mMaxX = INT_MIN;
    mMaxY = INT_MIN;
    for (std::vector<UGraphSeries>::iterator it = mSeries.begin(); it != mSeries.end(); ++it) {
        if (it->GetMinX() < mMinX)
            mMinX = it->GetMinX();
        if (it->GetMaxX() > mMaxX)
            mMaxX = it->GetMaxX();
        if (it->GetMinY() < mMinY)
            mMinY = it->GetMinY();
        if (it->GetMaxY() > mMaxY)
            mMaxY = it->GetMaxY();
    }
}

UGraph &UGraph::operator=(const UGraph &other)
{
    if (&other != this) {
        ClearAllSeries();
        mSeries.resize(other.mSeries.size());
        for (S32 i = other.mSeries.size() - 1; i >= 0; i--)
            mSeries[i] = other.mSeries[i];
        mTitle = other.mTitle;
        mXLabel = other.mXLabel;
        mYLabel = other.mYLabel;
        mMaxX = other.mMaxX;
        mMaxY = other.mMaxY;
        mMinX = other.mMinX;
        mMinY = other.mMinY;
    }
    return *this;
}
