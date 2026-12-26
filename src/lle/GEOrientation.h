// GEOrientation: three angles in radians (lle's exports).
#ifndef LLE_GEORIENTATION_H
#define LLE_GEORIENTATION_H

#include "LLEApi.h"
#include "../common/StaticAssert.h"

class FSFile;

class LLE_API GEOrientation {
public:
    GEOrientation() { mYaw = 0.0f; mPitch = 0.0f; mRoll = 0.0f; }
    GEOrientation(float yaw, float pitch, float roll) { mYaw = yaw; mPitch = pitch; mRoll = roll; }
    GEOrientation(const GEOrientation &other) { mYaw = other.mYaw; mPitch = other.mPitch; mRoll = other.mRoll; }
    ~GEOrientation() {}

    GEOrientation &operator=(const GEOrientation &other)
    {
        mYaw = other.mYaw;
        mPitch = other.mPitch;
        mRoll = other.mRoll;
        return *this;
    }

    float GetYaw() const { return mYaw; }
    float GetPitch() const { return mPitch; }
    float GetRoll() const { return mRoll; }
    void SetYaw(float yaw) { mYaw = yaw; }
    void SetPitch(float pitch) { mPitch = pitch; }
    void SetRoll(float roll) { mRoll = roll; }
    void Set(float yaw, float pitch, float roll) { mYaw = yaw; mPitch = pitch; mRoll = roll; }    // (our name)

    void Normalize();       // each angle from -pi to pi

    S32 Load(FSFile &file);
    S32 Save(FSFile &file);

private:
    float mYaw;
    float mPitch;
    float mRoll;
};

ASSERT_SIZE(GEOrientation, 12);

#endif
