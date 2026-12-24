// GEColor: red, green and blue, 0 to 1 (lle's exports).
#ifndef LLE_GECOLOR_H
#define LLE_GECOLOR_H

#include "LLEApi.h"
#include "../common/StaticAssert.h"

class FSFile;

class LLE_API GEColor {
public:
    GEColor() { mRed = 1.0f; mGreen = 1.0f; mBlue = 1.0f; }
    GEColor(float red, float green, float blue) { mRed = red; mGreen = green; mBlue = blue; }
    ~GEColor() {}

    GEColor &operator=(const GEColor &other)
    {
        mRed = other.mRed;
        mGreen = other.mGreen;
        mBlue = other.mBlue;
        return *this;
    }
    bool operator==(const GEColor &other) const
    {
        return mRed == other.mRed && mGreen == other.mGreen && mBlue == other.mBlue;
    }
    bool operator!=(const GEColor &other) const
    {
        return mRed != other.mRed || mGreen != other.mGreen || mBlue != other.mBlue;
    }

    float GetRed() const { return mRed; }
    float GetGreen() const { return mGreen; }
    float GetBlue() const { return mBlue; }
    void SetRed(float red) { mRed = red; }
    void SetGreen(float green) { mGreen = green; }
    void SetBlue(float blue) { mBlue = blue; }

    // each part to 0 to 1
    void Normalize()
    {
        mRed = mRed > 1.0f ? 1.0f : mRed < 0.0f ? 0.0f : mRed;
        mGreen = mGreen > 1.0f ? 1.0f : mGreen < 0.0f ? 0.0f : mGreen;
        mBlue = mBlue > 1.0f ? 1.0f : mBlue < 0.0f ? 0.0f : mBlue;
    }

    S32 Load(FSFile &file);
    S32 Save(FSFile &file);

private:
    float mRed;
    float mGreen;
    float mBlue;
};

ASSERT_SIZE(GEColor, 12);

#endif
