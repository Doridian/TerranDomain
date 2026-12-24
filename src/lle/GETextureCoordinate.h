// GETextureCoordinate: a place on a texture (lle's exports).
#ifndef LLE_GETEXTURECOORDINATE_H
#define LLE_GETEXTURECOORDINATE_H

#include "LLEApi.h"
#include "../common/StaticAssert.h"

class FSFileSpec;

class LLE_API GETextureCoordinate {
public:
    GETextureCoordinate() { mU = 0.0f; mV = 0.0f; }
    GETextureCoordinate(float u, float v) { mU = u; mV = v; }
    ~GETextureCoordinate() {}

    GETextureCoordinate &operator=(const GETextureCoordinate &other) { mU = other.mU; mV = other.mV; return *this; }
    bool operator==(const GETextureCoordinate &other) const { return mU == other.mU && mV == other.mV; }
    bool operator!=(const GETextureCoordinate &other) const { return mU != other.mU || mV != other.mV; }

    float GetU() const { return mU; }
    float GetV() const { return mV; }
    void SetU(float u) { mU = u; }
    void SetV(float v) { mV = v; }

    // leave the file where it was when they fail
    S32 Load(FSFileSpec &file);
    S32 Save(FSFileSpec &file);

private:
    float mU;
    float mV;
};

ASSERT_SIZE(GETextureCoordinate, 8);

#endif
