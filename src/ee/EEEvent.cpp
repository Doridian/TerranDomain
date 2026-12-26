#include "EEEvent.h"

#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"

EEEvent EEEvent::DAT_0093b1b8[kEventCount];
DbEffectRow DAT_00919e70[kEffectCount];
bool DAT_008af394 = true;

EEEvent::EEEvent()
    : mEffects(NULL), mEffectCount(0), mValue(0)
{
}

EEEvent::~EEEvent()
{
    if (mEffects != NULL)
        delete[] mEffects;
}

float FUN_005b9e98(float base, float amount, DbEffectRow *effect)
{
    float result = 0.0f;

    if (effect->add != 0.0f)
        result = amount + effect->add;
    else if (effect->multiply != 0.0f)
        result = base * effect->multiply + amount;
    else if (effect->set != 0.0f)
        result = effect->set;
    return result;
}

S32 FUN_005b9ee6(S32 base, S32 amount, DbEffectRow *effect)
{
    S32 result = 0;

    if (effect->add != 0.0f)
        result = (S32)effect->add + amount;
    else if (effect->multiply != 0.0f)
        result = (S32)(base * effect->multiply + 0.0001f) + amount;
    else if (effect->set != 0.0f)
        result = (S32)effect->set;
    return result;
}

void EEEvent::Create(FSFileSpec &events, FSFileSpec &effects)
{
    U32 read = 0;

    events.Open(kfsaRead);
    effects.Open(kfsaRead);
#ifdef PORT
    for (U32 i = 0; i < kEffectCount; i++)
        DbReadRow(effects, DAT_00919e70[i], read);
#else
    effects.Read((char *)DAT_00919e70, sizeof(DAT_00919e70), read);
#endif
    for (U32 j = 0; j < kEventCount; j++) {
        char name[100];
        events.Read((char *)name, sizeof(name), read);
        events.Read(DAT_0093b1b8[j].mValue);
        events.Read(DAT_0093b1b8[j].mEffectCount);
        U32 count = DAT_0093b1b8[j].mEffectCount;
        if (count > 0) {
            DAT_0093b1b8[j].mEffects = new U32[count];
            events.Read((char *)DAT_0093b1b8[j].mEffects, DAT_0093b1b8[j].mEffectCount * sizeof(U32), read);
        } else {
            DAT_0093b1b8[j].mEffects = NULL;
        }
    }
}
