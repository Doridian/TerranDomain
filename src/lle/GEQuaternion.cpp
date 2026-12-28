#include "GEQuaternion.h"

void GEQuaternion::ConvertFrom(const GETransformation &transformation)
{
    S32 next[3] = {1, 2, 0};
    float trace = transformation.GetElement(0, 0) + transformation.GetElement(1, 1) + transformation.GetElement(2, 2);
    float root;

    if (trace > 0.0f) {
        root = (float)sqrt(trace + 1.0f);
        mW = root * 0.5f;
        root = 0.5f / root;
        mX = (transformation.GetElement(1, 2) - transformation.GetElement(2, 1)) * root;
        mY = (transformation.GetElement(2, 0) - transformation.GetElement(0, 2)) * root;
        mZ = (transformation.GetElement(0, 1) - transformation.GetElement(1, 0)) * root;
    } else {
        // the greatest of the diagonal
        float elements[4];
        S32 i = 0;
        if (transformation.GetElement(1, 1) > transformation.GetElement(0, 0))
            i = 1;
        if (transformation.GetElement(2, 2) > transformation.GetElement(i, i))
            i = 2;
        S32 j = next[i];
        S32 k = next[j];
        root = (float)sqrt((transformation.GetElement(i, i)
                            - (transformation.GetElement(j, j) + transformation.GetElement(k, k))) + 1.0f);
        elements[i] = root * 0.5f;
        if (root != 0.0f)
            root = 0.5f / root;
        elements[3] = (transformation.GetElement(j, k) - transformation.GetElement(k, j)) * root;
        elements[j] = (transformation.GetElement(i, j) + transformation.GetElement(j, i)) * root;
        elements[k] = (transformation.GetElement(i, k) + transformation.GetElement(k, i)) * root;
        mX = elements[0];
        mY = elements[1];
        mZ = elements[2];
        mW = elements[3];
    }
    mX = -mX;
    mY = -mY;
    mZ = -mZ;
    Normalize();
}

void GEQuaternion::ConvertTo(GETransformation &transformation) const
{
    GEQuaternion unit(*this);
    unit.Normalize();

    float x2 = 2.0f * unit.mX;
    float y2 = 2.0f * unit.mY;
    float z2 = 2.0f * unit.mZ;
    float xx = unit.mX * x2;
    float xy = unit.mX * y2;
    float xz = unit.mX * z2;
    float yy = unit.mY * y2;
    float yz = unit.mY * z2;
    float zz = unit.mZ * z2;
    float wx = unit.mW * x2;
    float wy = unit.mW * y2;
    float wz = unit.mW * z2;

    transformation.SetElement(0, 0, 1.0f - (yy + zz));
    transformation.SetElement(0, 1, xy - wz);
    transformation.SetElement(0, 2, xz + wy);
    transformation.SetElement(0, 3, 0.0f);
    transformation.SetElement(1, 0, xy + wz);
    transformation.SetElement(1, 1, 1.0f - (xx + zz));
    transformation.SetElement(1, 2, yz - wx);
    transformation.SetElement(1, 3, 0.0f);
    transformation.SetElement(2, 0, xz - wy);
    transformation.SetElement(2, 1, yz + wx);
    transformation.SetElement(2, 2, 1.0f - (xx + yy));
    transformation.SetElement(2, 3, 0.0f);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    transformation.Normalize();
}

void GEQuaternion::Normalize()
{
    float scale = 1.0f / UMFastMath::Sqrt(UM_SQUARE(mX) + UM_SQUARE(mY) + UM_SQUARE(mZ) + UM_SQUARE(mW));
    mW *= scale;
    mX *= scale;
    mY *= scale;
    mZ *= scale;
}

#define kNearlySame 0.001f      // the angle's sine is too small to divide by

void GEQuaternion::Slerp(const GEQuaternion &to, float at, GEQuaternion &result) const
{
    float end[4];
    double angle;
    double cosine;
    double sine;
    double scale;
    double endScale;

    cosine = mX * to.mX + mY * to.mY + mZ * to.mZ + mW * to.mW;
    if (cosine < 0.0) {
        cosine = -cosine;
        end[0] = -to.mX;
        end[1] = -to.mY;
        end[2] = -to.mZ;
        end[3] = -to.mW;
    } else {
        end[0] = to.mX;
        end[1] = to.mY;
        end[2] = to.mZ;
        end[3] = to.mW;
    }
    if ((1.0 - cosine) > kNearlySame) {
        angle = UMArcCos((float)cosine);
        sine = UMSin((float)angle);
        scale = UMSin((float)((1.0 - at) * angle)) / sine;
        endScale = UMSin((float)(at * angle)) / sine;
    } else {
        scale = 1.0 - at;
        endScale = at;
    }
    result.mX = (float)(scale * mX + endScale * end[0]);
    result.mY = (float)(scale * mY + endScale * end[1]);
    result.mZ = (float)(scale * mZ + endScale * end[2]);
    result.mW = (float)(scale * mW + endScale * end[3]);
}
