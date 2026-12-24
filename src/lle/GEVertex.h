// GEVertex: a corner's colours, for a point given by its number (lle's
// exports).
#ifndef LLE_GEVERTEX_H
#define LLE_GEVERTEX_H

#include "GEColor.h"

class LLE_API GEVertex {
public:
    GEVertex() { mSpecularShininess = 1.0f; mPointIndex = 0; }
    GEVertex(const GEVertex &other)
    {
        mDiffuseColor = other.mDiffuseColor;
        mSpecularColor = other.mSpecularColor;
        mPrelitDiffuseColor = other.mPrelitDiffuseColor;
        mSpecularShininess = other.mSpecularShininess;
        mPointIndex = other.mPointIndex;
    }
    ~GEVertex() {}

    GEVertex &operator=(const GEVertex &other)
    {
        mDiffuseColor = other.mDiffuseColor;
        mSpecularColor = other.mSpecularColor;
        mPrelitDiffuseColor = other.mPrelitDiffuseColor;
        mSpecularShininess = other.mSpecularShininess;
        mPointIndex = other.mPointIndex;
        return *this;
    }

    const GEColor &GetDiffuseColor() const { return mDiffuseColor; }
    const GEColor &GetSpecularColor() const { return mSpecularColor; }
    const GEColor &GetPrelitDiffuseColor() const { return mPrelitDiffuseColor; }
    float GetSpecularShininess() const { return mSpecularShininess; }
    U32 GetPointIndex() const { return mPointIndex; }
    void SetSpecularShininess(float shininess) { mSpecularShininess = shininess; }
    void SetPointIndex(U32 index) { mPointIndex = index; }

private:
    void SetDiffuseColor(const GEColor &color) { mDiffuseColor = color; }
    void SetSpecularColor(const GEColor &color) { mSpecularColor = color; }
    void SetPrelitDiffuseColor(const GEColor &color) { mPrelitDiffuseColor = color; }

    GEColor mDiffuseColor;
    GEColor mSpecularColor;
    GEColor mPrelitDiffuseColor;
    float mSpecularShininess;
    U32 mPointIndex;
};

ASSERT_SIZE(GEVertex, 0x2c);

#endif
