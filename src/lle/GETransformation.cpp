#include "GETransformation.h"

#include "ErrorSystem.h"
#include "FSFile.h"
#include "UString.h"

const UString GETransformation::sTransformationStringID("GETransformation-TransformationData");

GETransformation::GETransformation()
{
    mElements[0][0] = 1.0f;
    mElements[0][1] = 0.0f;
    mElements[0][2] = 0.0f;
    mElements[0][3] = 0.0f;
    mElements[1][0] = 0.0f;
    mElements[1][1] = 1.0f;
    mElements[1][2] = 0.0f;
    mElements[1][3] = 0.0f;
    mElements[2][0] = 0.0f;
    mElements[2][1] = 0.0f;
    mElements[2][2] = 1.0f;
    mElements[2][3] = 0.0f;
    mElements[3][0] = 0.0f;
    mElements[3][1] = 0.0f;
    mElements[3][2] = 0.0f;
    mElements[3][3] = 1.0f;
}

GETransformation::GETransformation(const GETransformation &other)
{
    mElements[0][0] = other.mElements[0][0];
    mElements[0][1] = other.mElements[0][1];
    mElements[0][2] = other.mElements[0][2];
    mElements[0][3] = other.mElements[0][3];
    mElements[1][0] = other.mElements[1][0];
    mElements[1][1] = other.mElements[1][1];
    mElements[1][2] = other.mElements[1][2];
    mElements[1][3] = other.mElements[1][3];
    mElements[2][0] = other.mElements[2][0];
    mElements[2][1] = other.mElements[2][1];
    mElements[2][2] = other.mElements[2][2];
    mElements[2][3] = other.mElements[2][3];
    mElements[3][0] = other.mElements[3][0];
    mElements[3][1] = other.mElements[3][1];
    mElements[3][2] = other.mElements[3][2];
    mElements[3][3] = other.mElements[3][3];
}

GETransformation::GETransformation(const float elements[4][4])
{
    mElements[0][0] = elements[0][0];
    mElements[0][1] = elements[0][1];
    mElements[0][2] = elements[0][2];
    mElements[0][3] = elements[0][3];
    mElements[1][0] = elements[1][0];
    mElements[1][1] = elements[1][1];
    mElements[1][2] = elements[1][2];
    mElements[1][3] = elements[1][3];
    mElements[2][0] = elements[2][0];
    mElements[2][1] = elements[2][1];
    mElements[2][2] = elements[2][2];
    mElements[2][3] = elements[2][3];
    mElements[3][0] = elements[3][0];
    mElements[3][1] = elements[3][1];
    mElements[3][2] = elements[3][2];
    mElements[3][3] = elements[3][3];
}

GETransformation &GETransformation::operator=(const GETransformation &other)
{
    mElements[0][0] = other.mElements[0][0];
    mElements[0][1] = other.mElements[0][1];
    mElements[0][2] = other.mElements[0][2];
    mElements[0][3] = other.mElements[0][3];
    mElements[1][0] = other.mElements[1][0];
    mElements[1][1] = other.mElements[1][1];
    mElements[1][2] = other.mElements[1][2];
    mElements[1][3] = other.mElements[1][3];
    mElements[2][0] = other.mElements[2][0];
    mElements[2][1] = other.mElements[2][1];
    mElements[2][2] = other.mElements[2][2];
    mElements[2][3] = other.mElements[2][3];
    mElements[3][0] = other.mElements[3][0];
    mElements[3][1] = other.mElements[3][1];
    mElements[3][2] = other.mElements[3][2];
    mElements[3][3] = other.mElements[3][3];
    return *this;
}

bool GETransformation::operator==(const GETransformation &other)
{
    return GetElement(0, 0) == other.GetElement(0, 0) && GetElement(0, 1) == other.GetElement(0, 1)
        && GetElement(0, 2) == other.GetElement(0, 2) && GetElement(0, 3) == other.GetElement(0, 3)
        && GetElement(1, 0) == other.GetElement(1, 0) && GetElement(1, 1) == other.GetElement(1, 1)
        && GetElement(1, 2) == other.GetElement(1, 2) && GetElement(1, 3) == other.GetElement(1, 3)
        && GetElement(2, 0) == other.GetElement(2, 0) && GetElement(2, 1) == other.GetElement(2, 1)
        && GetElement(2, 2) == other.GetElement(2, 2) && GetElement(2, 3) == other.GetElement(2, 3)
        && GetElement(3, 0) == other.GetElement(3, 0) && GetElement(3, 1) == other.GetElement(3, 1)
        && GetElement(3, 2) == other.GetElement(3, 2) && GetElement(3, 3) == other.GetElement(3, 3);
}

bool GETransformation::operator==(const GE3DPoint &point) const
{
    return GetX() == point.GetX() && GetY() == point.GetY() && GetZ() == point.GetZ();
}

void GETransformation::Apply(const GETransformation &other, GETransformation &result) const
{
    // result may be either of the two
    float a00 = mElements[0][0];
    float a01 = mElements[0][1];
    float a02 = mElements[0][2];
    float a03 = mElements[0][3];
    float a10 = mElements[1][0];
    float a11 = mElements[1][1];
    float a12 = mElements[1][2];
    float a13 = mElements[1][3];
    float a20 = mElements[2][0];
    float a21 = mElements[2][1];
    float a22 = mElements[2][2];
    float a23 = mElements[2][3];
    float b00 = other.mElements[0][0];
    float b01 = other.mElements[0][1];
    float b02 = other.mElements[0][2];
    float b03 = other.mElements[0][3];
    float b10 = other.mElements[1][0];
    float b11 = other.mElements[1][1];
    float b12 = other.mElements[1][2];
    float b13 = other.mElements[1][3];
    float b20 = other.mElements[2][0];
    float b21 = other.mElements[2][1];
    float b22 = other.mElements[2][2];
    float b23 = other.mElements[2][3];

    result.mElements[0][0] = a00 * b00 + a01 * b10 + a02 * b20;
    result.mElements[0][1] = a00 * b01 + a01 * b11 + a02 * b21;
    result.mElements[0][2] = a00 * b02 + a01 * b12 + a02 * b22;
    result.mElements[0][3] = a00 * b03 + a01 * b13 + a02 * b23 + a03;
    result.mElements[1][0] = a10 * b00 + a11 * b10 + a12 * b20;
    result.mElements[1][1] = a10 * b01 + a11 * b11 + a12 * b21;
    result.mElements[1][2] = a10 * b02 + a11 * b12 + a12 * b22;
    result.mElements[1][3] = a10 * b03 + a11 * b13 + a12 * b23 + a13;
    result.mElements[2][0] = a20 * b00 + a21 * b10 + a22 * b20;
    result.mElements[2][1] = a20 * b01 + a21 * b11 + a22 * b21;
    result.mElements[2][2] = a20 * b02 + a21 * b12 + a22 * b22;
    result.mElements[2][3] = a20 * b03 + a21 * b13 + a22 * b23 + a23;
    result.mElements[3][0] = other.mElements[3][0];
    result.mElements[3][1] = other.mElements[3][1];
    result.mElements[3][2] = other.mElements[3][2];
    result.mElements[3][3] = other.mElements[3][3];
}

void GETransformation::Apply(const GE3DLine &line, GE3DLine &result) const
{
    GE3DPoint start;
    GEVector direction;

    Apply(line.GetStart(), start);
    Apply(line.GetDirection(), direction);
    result.Define(start, direction);
}

void GETransformation::Apply(const GE3DPlane &plane, GE3DPlane &result) const
{
    GE3DPoint point;
    GEVector normal;

    Apply(plane.GetPoint(), point);
    Apply(plane.GetNormal(), normal);
    result.Define(point, normal);
}

void GETransformation::ConvertToOrientation(GEOrientation &orientation) const
{
    orientation.SetYaw(GetYaw());
    orientation.SetPitch(GetPitch());
    orientation.SetRoll(GetRoll());
}

U32 GETransformation::GetChecksum() const
{
    return 0;
}

S32 GETransformation::Load(FSFile &file)
{
    S32 result = keseOK;
    for (S32 row = 0; row < 4; row++) {
        if (result != keseOK)
            break;
        for (U32 column = 0; column < 4; column++) {
            if (result != keseOK)
                break;
            result = file.Read(mElements[row][column]);
        }
    }
    return result;
}

void GETransformation::MakeIdentity()
{
    mElements[0][0] = 1.0f;
    mElements[0][1] = 0.0f;
    mElements[0][2] = 0.0f;
    mElements[0][3] = 0.0f;
    mElements[1][0] = 0.0f;
    mElements[1][1] = 1.0f;
    mElements[1][2] = 0.0f;
    mElements[1][3] = 0.0f;
    mElements[2][0] = 0.0f;
    mElements[2][1] = 0.0f;
    mElements[2][2] = 1.0f;
    mElements[2][3] = 0.0f;
    mElements[3][0] = 0.0f;
    mElements[3][1] = 0.0f;
    mElements[3][2] = 0.0f;
    mElements[3][3] = 1.0f;
}

void GETransformation::MakeInverse(GETransformation &result) const
{
    GE3DPoint moved;
    GE3DPoint back(-mElements[0][3], -mElements[1][3], -mElements[2][3]);

    result.mElements[0][0] = mElements[0][0];
    result.mElements[0][1] = mElements[1][0];
    result.mElements[0][2] = mElements[2][0];
    result.mElements[0][3] = 0.0f;
    result.mElements[1][0] = mElements[0][1];
    result.mElements[1][1] = mElements[1][1];
    result.mElements[1][2] = mElements[2][1];
    result.mElements[1][3] = 0.0f;
    result.mElements[2][0] = mElements[0][2];
    result.mElements[2][1] = mElements[1][2];
    result.mElements[2][2] = mElements[2][2];
    result.mElements[2][3] = 0.0f;
    result.mElements[3][0] = 0.0f;
    result.mElements[3][1] = 0.0f;
    result.mElements[3][2] = 0.0f;
    result.mElements[3][3] = 1.0f;
    result.Apply(back, moved);
    result.SetPosition(moved);
}

// Only the first row is of any use, and what it does to the position isn't
// right either. Nothing uses it.
void GETransformation::MakeLookAtTransform(GE3DPoint &eye, GE3DPoint &target)
{
    GEVector up(0.0f, 1.0f, 0.0f);
    GEVector right;
    GEVector newUp;
    GEVector forward;

    eye.ComputeVectorTo(target, forward);
    forward.Normalize();
    up.CrossProduct(forward, right);
    right.Normalize();
    right.CrossProduct(forward, newUp);
    newUp.Normalize();

    mElements[0][0] = right.GetX();
    mElements[0][1] = right.GetY();
    mElements[0][2] = right.GetZ();
    mElements[0][3] = -eye.GetX() * right.GetX() + eye.GetY() * right.GetY() + eye.GetZ() * right.GetZ();
    mElements[1][0] = 0.0f;
    mElements[1][1] = 0.0f;
    mElements[1][2] = 0.0f;
    mElements[1][3] = 1.0f;
}

void GETransformation::Normalize()
{
    for (U32 column = 0; column < 3; column++) {
        float scale = 1.0f / UMFastMath::Sqrt(mElements[0][column] * mElements[0][column]
                                              + mElements[1][column] * mElements[1][column]
                                              + mElements[2][column] * mElements[2][column]);
        mElements[0][column] *= scale;
        mElements[1][column] *= scale;
        mElements[2][column] *= scale;
    }
}

void GETransformation::Revolve(float yaw, float pitch, float roll)
{
    GETransformation old(*this);
    GETransformation turn(true);

    turn.mElements[0][3] = 0.0f;
    turn.mElements[1][3] = 0.0f;
    turn.mElements[2][3] = 0.0f;
    turn.mElements[3][0] = 0.0f;
    turn.mElements[3][1] = 0.0f;
    turn.mElements[3][2] = 0.0f;
    turn.mElements[3][3] = 1.0f;
    turn.SetOrientationYPR(yaw, pitch, roll);
    old.Apply(turn, *this);
}

void GETransformation::Rotate(float yaw, float pitch, float roll)
{
    GETransformation old(*this);
    GETransformation turn(true);

    turn.mElements[0][3] = 0.0f;
    turn.mElements[1][3] = 0.0f;
    turn.mElements[2][3] = 0.0f;
    turn.mElements[3][0] = 0.0f;
    turn.mElements[3][1] = 0.0f;
    turn.mElements[3][2] = 0.0f;
    turn.mElements[3][3] = 1.0f;
    turn.SetOrientationYPR(yaw, pitch, roll);
    turn.Apply(old, *this);
}

void GETransformation::Scale(float x, float y, float z)
{
    GETransformation old(*this);
    GETransformation scale(true);

    scale.SetScale(x, y, z);
    scale.SetPosition(0.0f, 0.0f, 0.0f);
    scale.Apply(old, *this);
}

S32 GETransformation::Save(FSFile &file) const
{
    S32 result = keseOK;
    for (S32 row = 0; row < 4; row++) {
        if (result != keseOK)
            break;
        for (U32 column = 0; column < 4; column++) {
            if (result != keseOK)
                break;
            result = file.Write(mElements[row][column]);
        }
    }
    return result;
}

void GETransformation::SetOrientationPRY(float yaw, float pitch, float roll)
{
    float cosYaw = UMCos(yaw);
    float sinYaw = UMSin(yaw);
    float minusSinYaw = -sinYaw;
    float cosPitch = UMCos(pitch);
    float sinPitch = UMSin(pitch);
    float minusSinPitch = -sinPitch;
    float cosRoll = UMCos(roll);
    float sinRoll = UMSin(roll);
    float first = sinRoll * minusSinPitch;
    float second = sinRoll * cosPitch;

    mElements[0][0] = cosRoll * cosYaw;
    mElements[0][1] = cosRoll * minusSinYaw;
    mElements[0][2] = -sinRoll;
    mElements[1][0] = first * cosYaw + cosPitch * sinYaw;
    mElements[1][1] = first * minusSinYaw + cosPitch * cosYaw;
    mElements[1][2] = cosRoll * minusSinPitch;
    mElements[2][0] = second * cosYaw + sinPitch * sinYaw;
    mElements[2][1] = second * minusSinYaw + sinPitch * cosYaw;
    mElements[2][2] = cosRoll * cosPitch;
}

void GETransformation::SetOrientationPYR(float yaw, float pitch, float roll)
{
    float cosYaw = UMCos(yaw);
    float sinYaw = UMSin(yaw);
    float cosPitch = UMCos(pitch);
    float sinPitch = UMSin(pitch);
    float minusSinPitch = -sinPitch;
    float cosRoll = UMCos(roll);
    float sinRoll = UMSin(roll);
    float minusSinRoll = -sinRoll;
    float first = cosPitch * sinYaw;
    float second = sinPitch * sinYaw;

    mElements[0][0] = cosRoll * cosYaw;
    mElements[0][1] = -sinYaw;
    mElements[0][2] = minusSinRoll * cosYaw;
    mElements[1][0] = first * cosRoll + sinRoll * minusSinPitch;
    mElements[1][1] = cosPitch * cosYaw;
    mElements[1][2] = first * minusSinRoll + cosRoll * minusSinPitch;
    mElements[2][0] = second * cosRoll + sinRoll * cosPitch;
    mElements[2][1] = sinPitch * cosYaw;
    mElements[2][2] = second * minusSinRoll + cosRoll * cosPitch;
}

void GETransformation::SetOrientationRPY(float yaw, float pitch, float roll)
{
    const float &cosYaw = UMCos(yaw);
    float sinYaw = UMSin(yaw);
    float minusSinYaw = -sinYaw;
    float cosPitch = UMCos(pitch);
    float sinPitch = UMSin(pitch);
    float cosRoll = UMCos(roll);
    float sinRoll = UMSin(roll);
    const float &minusSinRoll = -sinRoll;
    float first = minusSinRoll * sinPitch;
    float second = cosRoll * sinPitch;

    mElements[0][0] = first * sinYaw + cosRoll * cosYaw;
    mElements[0][1] = cosRoll * minusSinYaw + first * cosYaw;
    mElements[0][2] = minusSinRoll * cosPitch;
    mElements[1][0] = cosPitch * sinYaw;
    mElements[1][1] = cosPitch * cosYaw;
    mElements[1][2] = -sinPitch;
    mElements[2][0] = second * sinYaw + sinRoll * cosYaw;
    mElements[2][1] = sinRoll * minusSinYaw + second * cosYaw;
    mElements[2][2] = cosRoll * cosPitch;
}

void GETransformation::SetOrientationRYP(float yaw, float pitch, float roll)
{
    float cosYaw = UMCos(yaw);
    float sinYaw = UMSin(yaw);
    float minusSinYaw = -sinYaw;
    const float &cosPitch = UMCos(pitch);
    float sinPitch = UMSin(pitch);
    float minusSinPitch = -sinPitch;
    float cosRoll = UMCos(roll);
    float sinRoll = UMSin(roll);
    float minusSinRoll = -sinRoll;
    const float &first = cosRoll * minusSinYaw;
    float second = sinRoll * minusSinYaw;

    mElements[0][0] = cosRoll * cosYaw;
    mElements[0][1] = minusSinRoll * sinPitch + first * cosPitch;
    mElements[0][2] = first * minusSinPitch + minusSinRoll * cosPitch;
    mElements[1][0] = sinYaw;
    mElements[1][1] = cosPitch * cosYaw;
    mElements[1][2] = minusSinPitch * cosYaw;
    mElements[2][0] = sinRoll * cosYaw;
    mElements[2][1] = second * cosPitch + cosRoll * sinPitch;
    mElements[2][2] = second * minusSinPitch + cosRoll * cosPitch;
}

void GETransformation::SetOrientationYPR(float yaw, float pitch, float roll)
{
    float cosYaw = UMCos(yaw);
    float sinYaw = UMSin(yaw);
    float minusSinYaw = -sinYaw;
    float cosPitch = UMCos(pitch);
    float sinPitch = UMSin(pitch);
    float minusSinPitch = -sinPitch;
    float cosRoll = UMCos(roll);
    float sinRoll = UMSin(roll);
    float minusSinRoll = -sinRoll;
    float first = minusSinPitch * minusSinYaw;
    float second = minusSinPitch * cosYaw;

    mElements[0][0] = first * sinRoll + cosRoll * cosYaw;
    mElements[0][1] = cosPitch * minusSinYaw;
    mElements[0][2] = first * cosRoll + minusSinRoll * cosYaw;
    mElements[1][0] = second * sinRoll + cosRoll * sinYaw;
    mElements[1][1] = cosPitch * cosYaw;
    mElements[1][2] = second * cosRoll + minusSinRoll * sinYaw;
    mElements[2][0] = sinRoll * cosPitch;
    mElements[2][1] = sinPitch;
    mElements[2][2] = cosRoll * cosPitch;
}

void GETransformation::SetOrientationYRP(float yaw, float pitch, float roll)
{
    float cosYaw = UMCos(yaw);
    float sinYaw = UMSin(yaw);
    float minusSinYaw = -sinYaw;
    float cosPitch = UMCos(pitch);
    float sinPitch = UMSin(pitch);
    float minusSinPitch = -sinPitch;
    float cosRoll = UMCos(roll);
    float sinRoll = UMSin(roll);
    float minusSinRoll = -sinRoll;
    float first = minusSinRoll * cosYaw;
    float second = minusSinRoll * sinYaw;

    mElements[0][0] = cosRoll * cosYaw;
    mElements[0][1] = first * sinPitch + cosPitch * minusSinYaw;
    mElements[0][2] = first * cosPitch + minusSinPitch * minusSinYaw;
    mElements[1][0] = cosRoll * sinYaw;
    mElements[1][1] = second * sinPitch + cosPitch * cosYaw;
    mElements[1][2] = second * cosPitch + minusSinPitch * cosYaw;
    mElements[2][0] = sinRoll;
    mElements[2][1] = cosRoll * sinPitch;
    mElements[2][2] = cosRoll * cosPitch;
}

void GETransformation::SetScale(float x, float y, float z)
{
    mElements[0][0] = x;
    mElements[0][1] = 0.0f;
    mElements[0][2] = 0.0f;
    mElements[1][0] = 0.0f;
    mElements[1][1] = y;
    mElements[1][2] = 0.0f;
    mElements[2][0] = 0.0f;
    mElements[2][1] = 0.0f;
    mElements[2][2] = z;
    mElements[3][0] = 0.0f;
    mElements[3][1] = 0.0f;
    mElements[3][2] = 0.0f;
    mElements[3][3] = 1.0f;
}

bool GETransformation::Verify() const
{
    return true;
}

void GETransformation::ZeroOrientation()
{
    mElements[0][0] = 1.0f;
    mElements[0][1] = 0.0f;
    mElements[0][2] = 0.0f;
    mElements[1][0] = 0.0f;
    mElements[1][1] = 1.0f;
    mElements[1][2] = 0.0f;
    mElements[2][0] = 0.0f;
    mElements[2][1] = 0.0f;
    mElements[2][2] = 1.0f;
    mElements[3][0] = 0.0f;
    mElements[3][1] = 0.0f;
    mElements[3][2] = 0.0f;
    mElements[3][3] = 1.0f;
}

void GETransformation::ZeroOrientation(GETransformation &result) const
{
    result.mElements[0][0] = 1.0f;
    result.mElements[0][1] = 0.0f;
    result.mElements[0][2] = 0.0f;
    result.mElements[0][3] = mElements[0][3];
    result.mElements[1][0] = 0.0f;
    result.mElements[1][1] = 1.0f;
    result.mElements[1][2] = 0.0f;
    result.mElements[1][3] = mElements[1][3];
    result.mElements[2][0] = 0.0f;
    result.mElements[2][1] = 0.0f;
    result.mElements[2][2] = 1.0f;
    result.mElements[2][3] = mElements[2][3];
    result.mElements[3][0] = 0.0f;
    result.mElements[3][1] = 0.0f;
    result.mElements[3][2] = 0.0f;
    result.mElements[3][3] = 1.0f;
}
