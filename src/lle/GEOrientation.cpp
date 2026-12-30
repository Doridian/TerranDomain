#include "GEOrientation.h"

#include "ErrorSystem.h"
#include "FSFile.h"

#define kPi 3.1415927f
#define kTwoPi 6.2831855f

#ifdef PORT
// each step is compared unrounded, and the next starts from the stored one
static void NormalizeAngle(float &angle)
{
    KEPT turned = angle;

    while (turned > kPi) {
        turned = angle - kTwoPi;
        angle = turned;
    }
    turned = angle;
    while (turned < -kPi) {
        turned = angle + kTwoPi;
        angle = turned;
    }
}

void GEOrientation::Normalize()
{
    NormalizeAngle(mYaw);
    NormalizeAngle(mPitch);
    NormalizeAngle(mRoll);
}
#else
void GEOrientation::Normalize()
{
    while (mYaw > kPi)
        mYaw -= kTwoPi;
    while (mYaw < -kPi)
        mYaw += kTwoPi;
    while (mPitch > kPi)
        mPitch -= kTwoPi;
    while (mPitch < -kPi)
        mPitch += kTwoPi;
    while (mRoll > kPi)
        mRoll -= kTwoPi;
    while (mRoll < -kPi)
        mRoll += kTwoPi;
}
#endif

S32 GEOrientation::Load(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Read(mYaw);
        if (result == keseOK) {
            result = file.Read(mPitch);
            if (result == keseOK)
                result = file.Read(mRoll);
        }
        return result;
    }
    return kErrorNotOpen;
}

S32 GEOrientation::Save(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Write(mYaw);
        if (result == keseOK) {
            result = file.Write(mPitch);
            if (result == keseOK)
                result = file.Write(mRoll);
        }
        return result;
    }
    return kErrorNotOpen;
}
