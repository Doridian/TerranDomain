#include "GEColor.h"

#include "ErrorSystem.h"
#include "FSFile.h"

S32 GEColor::Load(FSFile &file)
{
    S32 result = file.Read(mRed);
    if (result == keseOK) {
        result = file.Read(mGreen);
        if (result == keseOK)
            result = file.Read(mBlue);
    }
    return result;
}

S32 GEColor::Save(FSFile &file)
{
    S32 result = file.Write(mRed);
    if (result == keseOK) {
        result = file.Write(mGreen);
        if (result == keseOK)
            result = file.Write(mBlue);
    }
    return result;
}
