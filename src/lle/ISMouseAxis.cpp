#include "ISMouse.h"

ISMouseAxis::ISMouseAxis(const UWideString &name, long *value, long &granularity)
    : mName(name), mValue(value)
{
    mGranularity = granularity;
}

ISMouseAxis::~ISMouseAxis()
{
}
