#include "GERectangle.h"

#include "ErrorSystem.h"
#include "FSFile.h"
#include "UString.h"

const UString GERectangle::sLeftID("GERectangle-Left");
const UString GERectangle::sTopID("GERectangle-Top");
const UString GERectangle::sRightID("GERectangle-Right");
const UString GERectangle::sBottomID("GERectangle-Bottom");

bool GERectangle::And(const GERectangle &other)
{
    bool result = Intersects(other);
    if (result) {
        if (mLeft < other.mLeft)
            mLeft = other.mLeft;
        if (mRight > other.mRight)
            mRight = other.mRight;
        if (mTop < other.mTop)
            mTop = other.mTop;
        if (mBottom > other.mBottom)
            mBottom = other.mBottom;
    }
    return result;
}

bool GERectangle::And(const GERectangle &other, GERectangle &result) const
{
    bool intersects = Intersects(other);
    if (intersects) {
        if (mLeft < other.mLeft)
            result.mLeft = other.mLeft;
        else
            if (mLeft < other.mLeft)
            result.mLeft = other.mLeft;
        else
            result.mLeft = mLeft;
        if (mRight > other.mRight)
            result.mRight = other.mRight;
        else
            result.mRight = mRight;
        if (mTop < other.mTop)
            result.mTop = other.mTop;
        else
            result.mTop = mTop;
        if (mBottom > other.mBottom)
            result.mBottom = other.mBottom;
        else
            result.mBottom = mBottom;
    }
    return intersects;
}

S32 GERectangle::Load(FSFile &file)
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

void GERectangle::RemoveIntersectingRectangle(const GERectangle &other, std::vector<GERectangle> &pieces) const
{
    bool hasLeft = false;
    bool hasRight = false;

    if (other.mLeft >= mLeft && other.mLeft <= mRight) {
        GERectangle piece(mLeft, mTop, other.mLeft, mBottom);
        pieces.push_back(piece);
        hasLeft = true;
    }
    if (other.mRight >= mLeft && other.mRight <= mRight) {
        GERectangle piece(other.mRight, mTop, mRight, mBottom);
        pieces.push_back(piece);
        hasRight = true;
    }
    if (other.mTop >= mTop && other.mTop <= mBottom) {
        GERectangle piece(hasLeft == true ? other.mLeft : mLeft, mTop, hasRight == true ? other.mRight : mRight,
                          other.mTop);
        pieces.push_back(piece);
    }
    if (other.mBottom >= mTop && other.mBottom <= mBottom) {
        GERectangle piece(hasLeft == true ? other.mLeft : mLeft, other.mBottom,
                          hasRight == true ? other.mRight : mRight, mBottom);
        pieces.push_back(piece);
    }
    if (pieces.size() == 0 && !other.Contains(*this))
        pieces.push_back(*this);
}

S32 GERectangle::Save(FSFile &file) const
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
