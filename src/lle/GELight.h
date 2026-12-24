// GELight: a light, and what's worked out from it (lle's exports).
#ifndef LLE_GELIGHT_H
#define LLE_GELIGHT_H

#include "GE3DPoint.h"
#include "GEColor.h"
#include "GEVector.h"

class LLE_API GELight {
public:
    GELight()
    {
        mStyle = 0;
        mIntensity = 1.0f;
        mRange = 0.0f;
        mAttenuation0 = 1.0f;
        mAttenuation1 = 0.0f;
        mAttenuation2 = 0.0f;
    }
    ~GELight() {}

    // without what's worked out: the computed colour, the range's inverse and
    // square, and the model's space
    GELight &operator=(const GELight &other)
    {
        mColor = other.mColor;
        mLocation = other.mLocation;
        mDirection = other.mDirection;
        mIntensity = other.mIntensity;
        mAttenuation0 = other.mAttenuation0;
        mAttenuation1 = other.mAttenuation1;
        mAttenuation2 = other.mAttenuation2;
        mIntensity = other.mIntensity;
        mRange = other.mRange;
        mStyle = other.mStyle;
        return *this;
    }

    const GEColor &GetColor() const { return mColor; }
    const GEColor &GetComputedColor() const { return mComputedColor; }      // times the intensity
    const GE3DPoint &GetLocation() const { return mLocation; }
    GE3DPoint &GetModelSpaceLocation() { return mModelSpaceLocation; }
    const GEVector &GetDirection() const { return mDirection; }
    GEVector &GetModelSpaceDirection() { return mModelSpaceDirection; }
    float GetAttenuation0() const { return mAttenuation0; }
    float GetAttenuation1() const { return mAttenuation1; }
    float GetAttenuation2() const { return mAttenuation2; }
    float GetIntensity() const { return mIntensity; }
    float GetRange() const { return mRange; }
    float GetRangeInverse() const { return mRangeInverse; }
    float GetRangeSquared() const { return mRangeSquared; }
    float GetModelSpaceRange() const { return mModelSpaceRange; }
    float GetModelSpaceRangeInverse() const { return mModelSpaceRangeInverse; }
    float GetModelSpaceRangeSquared() const { return mModelSpaceRangeSquared; }
    U32 GetStyle() const { return mStyle; }

    void SetColor(const GEColor &color)
    {
        mColor = color;
        mColor.Normalize();
        mComputedColor.SetRed(color.GetRed() * mIntensity);
        mComputedColor.SetGreen(color.GetGreen() * mIntensity);
        mComputedColor.SetBlue(color.GetBlue() * mIntensity);
    }
    void SetLocation(const GE3DPoint &location) { mLocation = location; }
    // the way the light goes; the way to it is what's kept
    void SetDirection(const GEVector &direction)
    {
        mDirection.SetX(-direction.GetX());
        mDirection.SetY(-direction.GetY());
        mDirection.SetZ(-direction.GetZ());
        mDirection.Normalize();
    }
    void SetAttenuation0(float attenuation) { mAttenuation0 = attenuation; }
    void SetAttenuation1(float attenuation) { mAttenuation1 = attenuation; }
    void SetAttenuation2(float attenuation) { mAttenuation2 = attenuation; }
    void SetIntensity(float intensity)
    {
        mIntensity = intensity;
        mComputedColor.SetRed(mColor.GetRed() * intensity);
        mComputedColor.SetGreen(mColor.GetGreen() * intensity);
        mComputedColor.SetBlue(mColor.GetBlue() * intensity);
    }
    void SetRange(float range)
    {
        mRange = range;
        mRangeSquared = range * range;
        mRangeInverse = range == 0.0f ? 0.0f : 1.0f / range;
    }
    void SetModelSpaceRange(float range)
    {
        mModelSpaceRange = range;
        mModelSpaceRangeInverse = range == 0.0f ? 0.0f : 1.0f / range;
        mModelSpaceRangeSquared = range * range;
    }
    void SetStyle(U32 style) { mStyle = style; }

private:
    GEColor mColor;
    GEColor mComputedColor;
    GE3DPoint mLocation;
    GE3DPoint mModelSpaceLocation;
    GEVector mDirection;
    GEVector mModelSpaceDirection;
    float mAttenuation0;
    float mAttenuation1;
    float mAttenuation2;
    float mIntensity;
    float mRange;
    float mRangeInverse;
    float mRangeSquared;
    float mModelSpaceRange;
    float mModelSpaceRangeInverse;
    float mModelSpaceRangeSquared;
    U32 mStyle;
};

ASSERT_SIZE(GELight, 0x74);

#endif
