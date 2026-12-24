#include "GETextureCoordinate.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"

S32 GETextureCoordinate::Load(FSFileSpec &file)
{
    S32 result;
    if (file.GetIsOpen()) {
        S32 position;
        result = file.GetPosition(position);
        if (result == keseOK) {
            result = file.Read(mU);
            if (result == keseOK)
                result = file.Read(mV);
            if (result != keseOK)
                file.SetPosition(position, kFSFromStart, false);
        }
    } else
        result = kErrorNotOpen;
    return result;
}

S32 GETextureCoordinate::Save(FSFileSpec &file)
{
    S32 result;
    if (file.GetIsOpen()) {
        S32 position;
        result = file.GetPosition(position);
        if (result == keseOK) {
            result = file.Write(mU);
            if (result == keseOK)
                result = file.Write(mV);
            if (result != keseOK)
                file.SetPosition(position, kFSFromStart, false);
        }
    } else
        result = kErrorNotOpen;
    return result;
}
