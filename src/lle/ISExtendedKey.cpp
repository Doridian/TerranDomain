#include "ISKey.h"

ISExtendedKey::ISExtendedKey(const ISKey *first, const ISKey *second, U32 index)
    : mName(first->GetName() + " and " + second->GetName()), mFirst(first), mSecond(second), mIndex(index)
{
}

ISExtendedKey::~ISExtendedKey()
{
}
