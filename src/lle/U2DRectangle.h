// U2DRectangle: a rectangle of longs or floats. A template: its members' names
// are ours, after GERectangle's, and so is the file's.
#ifndef LLE_U2DRECTANGLE_H
#define LLE_U2DRECTANGLE_H

#include "U2DPoint.h"

template <class T>
class U2DRectangle {
public:
    U2DRectangle() { mTop = 0; mLeft = 0; mBottom = 0; mRight = 0; }
    ~U2DRectangle() {}

    T GetLeft() const { return mLeft; }
    T GetTop() const { return mTop; }
    T GetRight() const { return mRight; }
    T GetBottom() const { return mBottom; }
    void SetTopLeft(const U2DPoint<T> &point) { mTop = point.GetY(); mLeft = point.GetX(); }
    void SetBottomRight(const U2DPoint<T> &point) { mBottom = point.GetY(); mRight = point.GetX(); }
    void Clear() { mTop = 0; mLeft = 0; mBottom = 0; mRight = 0; }
    void Extend(const U2DPoint<T> &point);

    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;

private:
    T mBottom;
    T mLeft;
    T mRight;
    T mTop;
};

template <class T>
void U2DRectangle<T>::Extend(const U2DPoint<T> &point)
{
    mLeft = GetLeft() < point.GetX() ? GetLeft() : point.GetX();
    mRight = GetRight() > point.GetX() ? GetRight() : point.GetX();
    mTop = GetTop() < point.GetY() ? GetTop() : point.GetY();
    mBottom = point.GetY() < mBottom ? mBottom : point.GetY();
}

template <class T>
S32 U2DRectangle<T>::Load(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Read(mLeft);
        if (result == keseOK) {
            result = file.Read(mTop);
            if (result == keseOK) {
                result = file.Read(mRight);
                if (result == keseOK)
                    result = file.Read(mBottom);
            }
        }
        return result;
    }
    return kErrorNotOpen;
}

template <class T>
S32 U2DRectangle<T>::Save(FSFile &file) const
{
    if (file.GetIsOpen()) {
        S32 result = file.Write(mLeft);
        if (result == keseOK) {
            result = file.Write(mTop);
            if (result == keseOK) {
                result = file.Write(mRight);
                if (result == keseOK)
                    result = file.Write(mBottom);
            }
        }
        return result;
    }
    return kErrorNotOpen;
}

#endif
