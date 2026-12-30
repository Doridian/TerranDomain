#include "GEVector.h"

#include "ErrorSystem.h"
#include "FSFile.h"
#include "GE3DPlane.h"
#include "UFloat.h"
#include "UString.h"

const UString GEVector::sVectorXStringID("GEVector-VectorX");
const UString GEVector::sVectorYStringID("GEVector-VectorY");
const UString GEVector::sVectorZStringID("GEVector-VectorZ");
const UString GEVector::sQuantizedVectorIndexStringID("GEVector-QuantizedVectorIndex");

// The sides of the cube are at -1 and 1; the grid is over the two other
// coordinates, in the order of x, y, z.
enum {
    kLeftSide,          // x = -1
    kFrontSide,         // y = -1
    kBottomSide,        // z = -1
    kRightSide,         // x = 1
    kBackSide,          // y = 1
    kTopSide,           // z = 1
    kSideCount
};

#define kGridSize 41
#define kGridStep 0.05f

struct GEVector::QuantizedVectorArray {
    QuantizedVectorArray();
    ~QuantizedVectorArray();

    GEVector mVectors[kGridSize][kSideCount * kGridSize];
    GE3DPlane *mPlanes[kSideCount];
};

GEVector::QuantizedVectorArray GEVector::sQuantizedVectorArray;
static GEVector sZeroVector;

GEVector::QuantizedVectorArray::QuantizedVectorArray()
{
    S32 x;
    S32 y;
    S32 z;
    GEVector vector;

    for (y = 0; y < kGridSize; y++)
        for (z = 0; z < kGridSize; z++) {
            vector.SetX(-1.0f);
            vector.SetY(y * kGridStep - 1.0f);
            vector.SetZ(z * kGridStep - 1.0f);
            vector.Normalize();
            mVectors[y][z + kLeftSide * kGridSize] = vector;
            vector.SetX(-vector.GetX());
            mVectors[y][z + kRightSide * kGridSize] = vector;
        }
    for (x = 0; x < kGridSize; x++)
        for (z = 0; z < kGridSize; z++) {
            vector.SetX(x * kGridStep - 1.0f);
            vector.SetY(-1.0f);
            vector.SetZ(z * kGridStep - 1.0f);
            vector.Normalize();
            mVectors[x][z + kFrontSide * kGridSize] = vector;
            vector.SetY(-vector.GetY());
            mVectors[x][z + kBackSide * kGridSize] = vector;
        }
    for (x = 0; x < kGridSize; x++)
        for (y = 0; y < kGridSize; y++) {
            vector.SetX(x * kGridStep - 1.0f);
            vector.SetY(y * kGridStep - 1.0f);
            vector.SetZ(-1.0f);
            vector.Normalize();
            mVectors[x][y + kBottomSide * kGridSize] = vector;
            vector.SetZ(-vector.GetZ());
            mVectors[x][y + kTopSide * kGridSize] = vector;
        }

    mPlanes[kLeftSide] = new GE3DPlane(GE3DPoint(-1.0f, 0.0f, 0.0f), GEVector(-1.0f, 0.0f, 0.0f));
    mPlanes[kFrontSide] = new GE3DPlane(GE3DPoint(0.0f, -1.0f, 0.0f), GEVector(0.0f, -1.0f, 0.0f));
    mPlanes[kBottomSide] = new GE3DPlane(GE3DPoint(0.0f, 0.0f, -1.0f), GEVector(0.0f, 0.0f, -1.0f));
    mPlanes[kRightSide] = new GE3DPlane(GE3DPoint(1.0f, 0.0f, 0.0f), GEVector(1.0f, 0.0f, 0.0f));
    mPlanes[kBackSide] = new GE3DPlane(GE3DPoint(0.0f, 1.0f, 0.0f), GEVector(0.0f, 1.0f, 0.0f));
    mPlanes[kTopSide] = new GE3DPlane(GE3DPoint(0.0f, 0.0f, 1.0f), GEVector(0.0f, 0.0f, 1.0f));
}

GEVector::QuantizedVectorArray::~QuantizedVectorArray()
{
    delete mPlanes[kLeftSide];
    delete mPlanes[kFrontSide];
    delete mPlanes[kBottomSide];
    delete mPlanes[kRightSide];
    delete mPlanes[kBackSide];
    delete mPlanes[kTopSide];
}

static inline S32 Round(float value) { return URound(value); }

#ifndef PORT
#pragma optimize("g", off)      // the original is, by what its code looks like
#endif

GEVector *GEVector::GetQuantizedVersion() const
{
    // The order of the variables on the stack, which the compiler takes from
    // their names, is the original's; the names but the first are ours.
    GEVector *theQuantizedVector = NULL;
    float onward;
    bool quantized;
    bool intersected;
    GE3DLine ray;
    float sideSteps = (float)(kGridSize - 1);
    bool includeXNegHalf = true;
    bool includeYNegHalf = true;
    bool includeXPosHalf = true;
    bool includeYPosHalf = true;
    bool includeZPosHalf = true;
    float planeAt;
    float across;

    quantized = false;
    if (mX != 0.0f || mY != 0.0f || mZ != 0.0f) {
        ray.SetDirection(*this);
        if (mX < 0.0f)
            includeXPosHalf = false;
        else
            includeXNegHalf = false;
        if (mY < 0.0f)
            includeYPosHalf = false;
        else
            includeYNegHalf = false;
        if (mZ < 0.0f)
            includeZPosHalf = false;
        if (includeZPosHalf) {
            intersected = ray.Intersects(*sQuantizedVectorArray.mPlanes[kTopSide], planeAt);
            if (intersected && planeAt > 0.0f) {
                across = mX * planeAt;
                onward = mY * planeAt;
                if (across >= -1.0f && across <= 1.0f && onward >= -1.0f && onward <= 1.0f) {
                    quantized = true;
                    across = (across + 1.0f) * 0.5f * sideSteps;
                    onward = (onward + 1.0f) * 0.5f * sideSteps;
                    theQuantizedVector = &sQuantizedVectorArray.mVectors[Round(across)][Round(onward) + kTopSide * kGridSize];
                }
            }
        }
        if (includeYPosHalf && !quantized) {
            intersected = ray.Intersects(*sQuantizedVectorArray.mPlanes[kBackSide], planeAt);
            if (intersected && planeAt > 0.0f) {
                across = mX * planeAt;
                onward = mZ * planeAt;
                if (across >= -1.0f && across <= 1.0f && onward >= -1.0f && onward <= 1.0f) {
                    quantized = true;
                    across = (across + 1.0f) * 0.5f * sideSteps;
                    onward = (onward + 1.0f) * 0.5f * sideSteps;
                    theQuantizedVector = &sQuantizedVectorArray.mVectors[Round(across)][Round(onward) + kBackSide * kGridSize];
                }
            }
        }
        if (includeXPosHalf && !quantized) {
            intersected = ray.Intersects(*sQuantizedVectorArray.mPlanes[kRightSide], planeAt);
            if (intersected && planeAt > 0.0f) {
                across = mY * planeAt;
                onward = mZ * planeAt;
                if (across >= -1.0f && across <= 1.0f && onward >= -1.0f && onward <= 1.0f) {
                    quantized = true;
                    across = (across + 1.0f) * 0.5f * sideSteps;
                    onward = (onward + 1.0f) * 0.5f * sideSteps;
                    theQuantizedVector = &sQuantizedVectorArray.mVectors[Round(across)][Round(onward) + kRightSide * kGridSize];
                }
            }
        }
        if (includeXNegHalf && !quantized) {
            intersected = ray.Intersects(*sQuantizedVectorArray.mPlanes[kLeftSide], planeAt);
            if (intersected && planeAt > 0.0f) {
                across = mY * planeAt;
                onward = mZ * planeAt;
                if (across >= -1.0f && across <= 1.0f && onward >= -1.0f && onward <= 1.0f) {
                    quantized = true;
                    across = (across + 1.0f) * 0.5f * sideSteps;
                    onward = (onward + 1.0f) * 0.5f * sideSteps;
                    theQuantizedVector = &sQuantizedVectorArray.mVectors[Round(across)][Round(onward) + kLeftSide * kGridSize];
                }
            }
        }
        if (includeYNegHalf && !quantized) {
            intersected = ray.Intersects(*sQuantizedVectorArray.mPlanes[kFrontSide], planeAt);
            if (intersected && planeAt > 0.0f) {
                across = mX * planeAt;
                onward = mZ * planeAt;
                if (across >= -1.0f && across <= 1.0f && onward >= -1.0f && onward <= 1.0f) {
                    quantized = true;
                    across = (across + 1.0f) * 0.5f * sideSteps;
                    onward = (onward + 1.0f) * 0.5f * sideSteps;
                    theQuantizedVector = &sQuantizedVectorArray.mVectors[Round(across)][Round(onward) + kFrontSide * kGridSize];
                }
            }
        }
        if (!quantized) {
            intersected = ray.Intersects(*sQuantizedVectorArray.mPlanes[kBottomSide], planeAt);
            if (intersected && planeAt > 0.0f) {
                across = mX * planeAt;
                onward = mY * planeAt;
                if (across >= -1.0f && across <= 1.0f && onward >= -1.0f && onward <= 1.0f) {
                    quantized = true;
                    across = (across + 1.0f) * 0.5f * sideSteps;
                    onward = (onward + 1.0f) * 0.5f * sideSteps;
                    theQuantizedVector = &sQuantizedVectorArray.mVectors[Round(across)][Round(onward) + kBottomSide * kGridSize];
                }
            }
        }
    } else
        theQuantizedVector = &sZeroVector;
    ES_VERIFY_AT(ES_SOURCE("Graphics Engine\\GEVector.cpp"), 384, theQuantizedVector != NULL);
    return theQuantizedVector;
}

#ifndef PORT
#pragma optimize("", on)
#endif

S32 GEVector::Load(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Read(mX);
        if (result == keseOK) {
            result = file.Read(mY);
            if (result == keseOK)
                result = file.Read(mZ);
        }
        return result;
    }
    return kErrorNotOpen;
}

S32 GEVector::Save(FSFile &file) const
{
    if (file.GetIsOpen()) {
        S32 result = file.Write(mX);
        if (result == keseOK) {
            result = file.Write(mY);
            if (result == keseOK)
                result = file.Write(mZ);
        }
        return result;
    }
    return kErrorNotOpen;
}

S32 GEVector::LoadQuantizedIndex(FSFile &file, GEVector *&vector)
{
    S32 result;
    if (file.GetIsOpen()) {
        unsigned short index;
        result = file.Read(index);
        if (result == keseOK) {
            if (index < kGridSize * kSideCount * kGridSize)
                vector = (GEVector *)sQuantizedVectorArray.mVectors + index;
            else
                vector = &sZeroVector;
        }
    } else
        result = kErrorNotOpen;
    return result;
}

S32 GEVector::SaveQuantizedIndex(FSFile &file) const
{
    unsigned short index = (unsigned short)(GetQuantizedVersion() - &sQuantizedVectorArray.mVectors[0][0]);
    if (file.GetIsOpen())
        return file.Write(index);
    return kErrorNotOpen;
}
