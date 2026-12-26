// "Scenario Manager\EESMMediaStrings.cpp" (an assertion's path).
#include "EESMMediaStrings.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UString.h"

S32 EESMMediaStrings::FUN_005b5650(const UString &name, U32, const UWideString &text)
{
    S32 result;
    if (name == "2_History") {
        mHistory = text; result = keseOK;
    }
    else if (name == "3_Instructions") {
        mInstructions = text; result = keseOK;
    }
    else if (name == "0_Hints") {
        mHints = text; result = keseOK;
    }
    else if (name == "1_After Math") {
        mAfterMath = text; result = keseOK;
    }
    else
        result = 3;
    return result;
}

S32 EESMMediaStrings::FUN_005b56ca(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    result = mAfterMath.Load(*file);
    if (result == keseOK)
        result = mHints.Load(*file);
    if (result == keseOK)
        result = mHistory.Load(*file);
    if (result == keseOK)
        result = mMovie.Load(*file);
    if (result == keseOK)
        result = mUnknown50.Load(*file);
    if (result == keseOK)
        result = mInstructions.Load(*file);
    if (result == keseOK)
        result = mPicture.Load(*file);
    return result;
}

S32 EESMMediaStrings::FUN_005b571e(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    result = mAfterMath.Save(*file);
    if (result == keseOK)
        result = mHints.Save(*file);
    if (result == keseOK)
        result = mHistory.Save(*file);
    if (result == keseOK)
        result = mMovie.Save(*file);
    if (result == keseOK)
        result = mUnknown50.Save(*file);
    if (result == keseOK)
        result = mInstructions.Save(*file);
    if (result == keseOK)
        result = mPicture.Save(*file);
    return result;
}

S32 EESMMediaStrings::FUN_005b5772(const UString &name, U32)
{
    S32 result;

    if (name == "2_History")
        result = keseOK;
    else if (name == "3_Instructions")
        result = keseOK;
    else if (name == "0_Hints")
        result = keseOK;
    else if (name == "1_After Math")
        result = keseOK;
    else
        result = 3;
    return result;
}
