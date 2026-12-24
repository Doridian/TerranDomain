#include "ISDevice.h"

#include "ErrorSystem.h"

std::vector<ISDevice *> ISDevice::sDevices;

ISDevice::ISDevice(const UString &name) : mName(name)
{
    mIsSuspended = false;
    sDevices.push_back(this);
}

ISDevice::~ISDevice()
{
}

S32 ISDevice::GetDevice(U32 index, ISDevice *&device)
{
    if (index < sDevices.size()) {
        device = sDevices[index];
        return keseOK;
    }
    return kErrorOutOfRange;
}
