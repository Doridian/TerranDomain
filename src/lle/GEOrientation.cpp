#include "GEOrientation.h"

#include "ErrorSystem.h"
#include "FSFile.h"

#define kPi 3.1415927f
#define kTwoPi 6.2831855f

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
