// U2DConvexHull: the convex hull of points, as a polygon, and which tiles of
// the ground it's over (see U2DPolygon.h).
#ifndef LLE_U2DCONVEXHULL_H
#define LLE_U2DCONVEXHULL_H

#include "GE3DLine.h"
#include "TMTimer.h"
#include "U2DPolygon.h"

template <class T>
class U2DConvexHull : public U2DPolygon<T> {
public:
    typedef std::map<S32, std::pair<S32, S32> > Rows;
    typedef typename Rows::value_type Row;   // y: the first and the last x

    U2DConvexHull() {}

    virtual float ComputeArea();
    virtual void SetPoints(const std::vector<U2DPoint<T> > &points, bool isValid);
    virtual S32 Load(FSFile &file);
    virtual S32 Save(FSFile &file) const;
    virtual bool Contains(const U2DPoint<T> &point) const;
    virtual void GetTileRows(Rows &rows) const;         // the tiles its edges go through
    virtual void AddTileRows(const GE3DLine &line, Rows &rows) const;
    virtual void Validate(bool isValid);

    void Clear();

private:
    float mArea;                                        // not set before SetPoints
};

template <class T>
float U2DConvexHull<T>::ComputeArea()
{
    mArea = 0;
    if (this->mPoints.size() >= 3) {
        U2DPoint<float> first = U2DToFloat(*this->mPoints.begin());
        for (S32 i = this->mPoints.size() - 1; i >= 2; i--)
            mArea += ((this->mPoints[i].GetX() - first.GetX()) * (this->mPoints[i - 1].GetY() - first.GetY()) -
                      (this->mPoints[i - 1].GetX() - first.GetX()) * (this->mPoints[i].GetY() - first.GetY())) * 0.5f;
    } else {
        mArea = this->mPoints.size();
    }
    return mArea;
}

template <class T>
void U2DConvexHull<T>::SetPoints(const std::vector<U2DPoint<T> > &points, bool isValid)
{
    Clear();
    this->mPoints.resize(points.size());
    if (points.size() > 0) {
        this->mBounds.SetTopLeft(points.back());
        this->mBounds.SetBottomRight(points.back());
        this->mPoints[this->mPoints.size() - 1] = points[this->mPoints.size() - 1];
    }
    for (S32 i = points.size() - 2; i >= 0; i--) {
        this->mPoints[i] = points[i];
        this->mBounds.Extend(this->mPoints[i]);
    }
    Validate(isValid);
    ComputeArea();
}

template <class T>
S32 U2DConvexHull<T>::Load(FSFile &file)
{
    return U2DPolygon<T>::Load(file);
}

template <class T>
S32 U2DConvexHull<T>::Save(FSFile &file) const
{
    return U2DPolygon<T>::Save(file);
}

template <class T>
bool U2DConvexHull<T>::Contains(const U2DPoint<T> &point) const
{
    S32 count = this->mPoints.size();
    bool result = count != 0;
    for (S32 i = 0; result && i < count; i++)
        result = point.GetSide(this->mPoints[i], this->mPoints[(i + count - 1) % count]) <= 0;
    return result;
}

template <class T>
void U2DConvexHull<T>::GetTileRows(Rows &rows) const
{
    GE3DLine line;
    U32 count = this->GetPointCount();
    for (U32 i = 0; i < count; i++) {
        U2DPoint<T> start(this->mPoints[i]);
        U2DPoint<T> end(this->mPoints[(i + 1) % count]);
        line.SetStart(GE3DPoint(start.GetX(), start.GetY(), 0.0f));
        line.SetDirection(GEVector(end.GetX() - start.GetX(), end.GetY() - start.GetY(), 0.0f));
        AddTileRows(line, rows);
    }
}

// The tile of a place, but 0 is in the one below, and the whole negative
// numbers, too
inline S32 U2DGetTile(float value)
{
    return value > 0.0f ? (S32)value : (S32)value - 1;
}

// From the tile of the line's start to that of its end, one step in x or in y
// at a time: in x when it crosses the edge to the next column
template <class T>
void U2DConvexHull<T>::AddTileRows(const GE3DLine &line, Rows &rows) const
{
    GE3DLine edge(GE3DPoint(0.0f, 0.0f, 0.0f), GEVector(0.0f, 1.0f, 0.0f));
    GE3DPoint end;
    GE3DPoint start;
    start = line.GetStart();
    S32 startX = U2DGetTile(start.GetX());
    S32 startY = U2DGetTile(start.GetY());
    line.GetPointAt(1.0f, end);
    S32 endX = U2DGetTile(end.GetX());
    S32 endY = U2DGetTile(end.GetY());
    S32 width = UMAbs(endX - startX);
    S32 height = UMAbs(endY - startY);
    S32 stepX;
    S32 stepY;
    float edgeOffset;
    float at;
    float edgeAt;
    if (line.GetDirection().GetX() >= 0.0f) {
        stepX = 1;
        edgeOffset = 1.0f;
    } else {
        stepX = -1;
        edgeOffset = 0.0f;
    }
    if (line.GetDirection().GetY() >= 0.0f)
        stepY = 1;
    else
        stepY = -1;
    S32 x = startX;
    S32 y = startY;
    for (;;) {
        S32 across = UMAbs(x - startX);
        S32 up = UMAbs(y - startY);
        if (across > width || up > height)
            break;
        typename Rows::iterator row = rows.find(y);
        if (row != rows.end()) {
            (*row).second.first = (*row).second.first < x ? (*row).second.first : x;
            (*row).second.second = (*row).second.second > x ? (*row).second.second : x;
        } else {
            rows.insert(Row(y, std::pair<S32, S32>(x, x)));
        }
        edge.SetStart(GE3DPoint(x + edgeOffset, (float)y, 0.0f));
        if (line.IntersectsIn2D(edge, at, edgeAt) && edgeAt >= -0.00001f && edgeAt <= 1.0001f)
            x += stepX;
        else
            y += stepY;
    }
}

template <class T>
void U2DConvexHull<T>::Validate(bool isValid)
{
    U2DGrahamsAlgorithm<T> algorithm;
    TMGetTime();                                        // for measurements that aren't there any more
    if (!isValid) {
        std::sort(this->mPoints.begin(), this->mPoints.end());
        typename std::vector<U2DPoint<T> >::iterator last = std::unique(this->mPoints.begin(), this->mPoints.end());
        if (last != this->mPoints.end())
            this->mPoints.erase(last, this->mPoints.end());
    }
    if (this->mPoints.size() >= 3) {
        algorithm.Compute(this->mPoints, this->mPoints);
        TMGetTime();
    }
    this->ComputeCenter();
}

template <class T>
void U2DConvexHull<T>::Clear()
{
    this->mBounds.Clear();
    this->mPoints.clear();
    mArea = 0;
    this->mCenter.SetXY(0, 0);
}

#endif
