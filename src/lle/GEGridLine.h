// GEGridLine: a line from a corner of a tile to another, which the renderer draws on
// the ground (GERasterizer::DrawGridLines). The game has the edges of areas in them. The
// names are ours. A template, as the constructor is never inline.
#ifndef LLE_GEGRIDLINE_H
#define LLE_GEGRIDLINE_H

#include "U2DPoint.h"

template <class T>
struct GEGridLine {
    GEGridLine(const U2DPoint<T> &start, const U2DPoint<T> &end);

    U2DPoint<T> mStart;                         // 0
    U2DPoint<T> mEnd;                           // 8
};

template <class T>
GEGridLine<T>::GEGridLine(const U2DPoint<T> &start, const U2DPoint<T> &end)
{
    mStart = start;
    mEnd = end;
}

#endif
