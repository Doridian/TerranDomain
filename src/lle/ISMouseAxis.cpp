#include "ISMouse.h"

ISMouseAxis::ISMouseAxis(const UWideString &name, S32 *value, S32 &granularity)
    : mName(name), mValue(value)
{
    mGranularity = granularity;
}

ISMouseAxis::~ISMouseAxis()
{
}
