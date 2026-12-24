// GETransformation: a 4 by 4 matrix, applied to a column: the position is the
// fourth column, and the fourth row is always 0, 0, 0, 1 (lle's exports).
#ifndef LLE_GETRANSFORMATION_H
#define LLE_GETRANSFORMATION_H

#include "GE3DLine.h"
#include "GE3DPlane.h"
#include "GEOrientation.h"
#include "UMath.h"

#ifndef kUMHalfPi
#define kUMHalfPi 1.5707964f         // UMath.h has it once the geometry is in
#endif

class LLE_API GETransformation {
public:
    GETransformation();                 // the identity
    GETransformation(bool) {}           // nothing set
    GETransformation(const float elements[4][4]);
    GETransformation(const GETransformation &other);
    ~GETransformation() {}

    GETransformation &operator=(const GETransformation &other);
    bool operator==(const GETransformation &other);
    bool operator==(const GE3DPoint &point) const;

    void Apply(const GE2DPoint &point, GE2DPoint &result) const
    {
        result.SetX(point.GetX() * mElements[0][0] + point.GetY() * mElements[0][1] + mElements[0][3]);
        result.SetY(point.GetX() * mElements[1][0] + point.GetY() * mElements[1][1] + mElements[1][3]);
    }
    void Apply(const GE3DPoint &point, GE3DPoint &result) const
    {
        result.SetX(point.GetX() * mElements[0][0] + point.GetY() * mElements[0][1]
                    + point.GetZ() * mElements[0][2] + mElements[0][3]);
        result.SetY(point.GetX() * mElements[1][0] + point.GetY() * mElements[1][1]
                    + point.GetZ() * mElements[1][2] + mElements[1][3]);
        result.SetZ(point.GetX() * mElements[2][0] + point.GetY() * mElements[2][1]
                    + point.GetZ() * mElements[2][2] + mElements[2][3]);
    }
    void Apply(const GEVector &vector, GEVector &result) const
    {
        result.SetX(vector.GetX() * mElements[0][0] + vector.GetY() * mElements[0][1]
                    + vector.GetZ() * mElements[0][2]);
        result.SetY(vector.GetX() * mElements[1][0] + vector.GetY() * mElements[1][1]
                    + vector.GetZ() * mElements[1][2]);
        result.SetZ(vector.GetX() * mElements[2][0] + vector.GetY() * mElements[2][1]
                    + vector.GetZ() * mElements[2][2]);
    }
    // other first, then this one
    void Apply(const GETransformation &other, GETransformation &result) const;
    void Apply(const GE3DLine &line, GE3DLine &result) const;
    void Apply(const GE3DPlane &plane, GE3DPlane &result) const;

    float DistanceTo(const GE3DPoint &point) const
    {
        return (float)sqrt((point.GetX() - GetX()) * (point.GetX() - GetX())
                           + (point.GetY() - GetY()) * (point.GetY() - GetY())
                           + (point.GetZ() - GetZ()) * (point.GetZ() - GetZ()));
    }
    float DistanceTo(const GETransformation &other) const { return UMFastMath::Sqrt(DistanceSquaredTo(other)); }
    float DistanceSquaredTo(const GE3DPoint &point) const
    {
        return (point.GetX() - GetX()) * (point.GetX() - GetX()) + (point.GetY() - GetY()) * (point.GetY() - GetY())
            + (point.GetZ() - GetZ()) * (point.GetZ() - GetZ());
    }
    float DistanceSquaredTo(const GETransformation &other) const
    {
        return (GetX() - other.GetX()) * (GetX() - other.GetX()) + (GetY() - other.GetY()) * (GetY() - other.GetY())
            + (GetZ() - other.GetZ()) * (GetZ() - other.GetZ());
    }

    float GetElement(U32 row, U32 column) const { return mElements[row][column]; }
    void SetElement(U32 row, U32 column, float value) { mElements[row][column] = value; }

    GE3DPoint GetPosition() const { return GE3DPoint(GetX(), GetY(), GetZ()); }
    void GetPosition(GE3DPoint &position) const
    {
        position.SetX(mElements[0][3]);
        position.SetY(mElements[1][3]);
        position.SetZ(mElements[2][3]);
    }
    float GetX() const { return mElements[0][3]; }
    float GetY() const { return mElements[1][3]; }
    float GetZ() const { return mElements[2][3]; }
    void SetX(float x) { mElements[0][3] = x; }
    void SetY(float y) { mElements[1][3] = y; }
    void SetZ(float z) { mElements[2][3] = z; }
    void SetPosition(const GE3DPoint &position) { SetPosition(position.GetX(), position.GetY(), position.GetZ()); }
    void SetPosition(float x, float y, float z) { mElements[0][3] = x; mElements[1][3] = y; mElements[2][3] = z; }
    void Translate(const GEVector &offset) { Translate(offset.GetX(), offset.GetY(), offset.GetZ()); }
    void Translate(float x, float y, float z)
    {
        mElements[0][3] = x + mElements[0][3];
        mElements[1][3] = y + mElements[1][3];
        mElements[2][3] = z + mElements[2][3];
    }

    float GetYaw() const { return UMArcTan2(mElements[1][0], mElements[0][0]); }
    float GetPitch() const { return UMArcCos(-mElements[2][1]) - kUMHalfPi; }
    float GetRoll() const { return UMArcTan2(mElements[2][0], mElements[0][0]); }
    void ConvertToOrientation(GEOrientation &orientation) const;

    // about its own axes, and about the space's
    void Revolve(const GEOrientation &orientation) { Revolve(orientation.GetYaw(), orientation.GetPitch(), orientation.GetRoll()); }
    void Revolve(float yaw, float pitch, float roll);
    void Rotate(const GEOrientation &orientation) { Rotate(orientation.GetYaw(), orientation.GetPitch(), orientation.GetRoll()); }
    void Rotate(float yaw, float pitch, float roll);
    void Scale(float scale) { Scale(scale, scale, scale); }
    void Scale(float x, float y, float z);
    void SetScale(float scale) { SetScale(scale, scale, scale); }
    void SetScale(float x, float y, float z);

    // yaw turns about z, pitch about x, roll about y; the names have the order
    // of the matrices. They leave the position alone
    void SetOrientationPRY(const GEOrientation &orientation) { SetOrientationPRY(orientation.GetYaw(), orientation.GetPitch(), orientation.GetRoll()); }
    void SetOrientationPRY(float yaw, float pitch, float roll);
    void SetOrientationPYR(const GEOrientation &orientation) { SetOrientationPYR(orientation.GetYaw(), orientation.GetPitch(), orientation.GetRoll()); }
    void SetOrientationPYR(float yaw, float pitch, float roll);
    void SetOrientationRPY(const GEOrientation &orientation) { SetOrientationRPY(orientation.GetYaw(), orientation.GetPitch(), orientation.GetRoll()); }
    void SetOrientationRPY(float yaw, float pitch, float roll);
    void SetOrientationRYP(const GEOrientation &orientation) { SetOrientationRYP(orientation.GetYaw(), orientation.GetPitch(), orientation.GetRoll()); }
    void SetOrientationRYP(float yaw, float pitch, float roll);
    void SetOrientationYPR(const GEOrientation &orientation) { SetOrientationYPR(orientation.GetYaw(), orientation.GetPitch(), orientation.GetRoll()); }
    void SetOrientationYPR(float yaw, float pitch, float roll);
    void SetOrientationYRP(const GEOrientation &orientation) { SetOrientationYRP(orientation.GetYaw(), orientation.GetPitch(), orientation.GetRoll()); }
    void SetOrientationYRP(float yaw, float pitch, float roll);
    void ZeroOrientation();
    void ZeroOrientation(GETransformation &result) const;

    void MakeIdentity();
    // of one that only turns and moves
    void MakeInverse(GETransformation &result) const;
    void MakeLookAtTransform(GE3DPoint &eye, GE3DPoint &target);
    void Normalize();                   // takes the scale out

    U32 GetChecksum() const;
    bool Verify() const;
    void Dump() const {}
    U32 SizeOf() { return sizeof(*this); }
    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;

private:
    float mElements[4][4];              // row, column

    static const UString sTransformationStringID;
};

ASSERT_SIZE(GETransformation, 0x40);

#endif
