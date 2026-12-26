#include "EEUnitAreaEffectList.h"

#include "../lle/GE2DPoint.h"

// All morale is one kind here (our names)
static inline bool IsMorale(S32 kind)
{
    return kind == kAreaEffectMorale || kind == kAreaEffectMoraleFromBuildings
        || kind == kAreaEffectMoraleFromMilitaryHeroes;
}

static inline bool IsStronger(EEAreaEffect *effect, EEAreaEffect *other)
{
    U32 strength = effect->FUN_006635e6();
    return strength > other->FUN_006635e6();
}

void EEUnitAreaEffectList::FUN_00664def(EEAreaEffect *effect)
{
    Add(effect);
}

void EEUnitAreaEffectList::FUN_00664e0b(EEAreaEffect *effect)
{
    S32 kind = effect->mTemplate->mKind;
    std::vector<EEAreaEffect *>::iterator same = mItems.begin();
    std::vector<EEAreaEffect *>::iterator last = mItems.end();

    while (true) {
        if (same == last)
            break;
        S32 like = (*same)->mTemplate->mKind;
        if (kind == like || (IsMorale(kind) && IsMorale(like)))
            break;
        ++same;
    }
    if (same != last) {
        if (!IsStronger(effect, *same))
            return;
        FUN_0055ceef(*same);
    }
    if (effect != NULL)
        Add(effect);
}

void EEUnitAreaEffectList::FUN_00664ea1(S32 kind, S32 &before, S32 &value, EEComplexUnit *unit)
{
    for (std::vector<EEAreaEffect *>::iterator effect = mItems.begin(); effect != mItems.end(); ++effect) {
        if ((*effect)->FUN_0066354c(kind, before, &value))
            (*effect)->FUN_006648cc((EEUnit *)unit);
    }
}

void EEUnitAreaEffectList::FUN_00664edb()
{
    EEUnitAreaEffectList strongest;

    for (std::vector<EEAreaEffect *>::iterator effect = mItems.begin(); effect != mItems.end(); ++effect)
        strongest.FUN_00664e0b(*effect);
    FUN_005f1820(strongest);
    mItems.size();                      // no code, but less is inlined before it
}

void EEUnitAreaEffectList::FUN_00664f22()
{
    for (std::vector<EEAreaEffect *>::iterator effect = mItems.begin(); effect != mItems.end(); ++effect)
        (*effect)->Slot3c();
}

void EEUnitAreaEffectList::FUN_00664f3d(const GE2DPoint &location, float height)
{
    for (std::vector<EEAreaEffect *>::iterator effect = mItems.begin(); effect != mItems.end(); ++effect) {
        (*effect)->mLocation = location;
        (*effect)->Slot44((S32)height);
    }
}

void EEUnitAreaEffectList::FUN_00664f83(EEComplexUnit *unit, float milliseconds)
{
    for (std::vector<EEAreaEffect *>::iterator effect = mItems.begin(); effect != mItems.end(); ++effect)
        (*effect)->Slot48(unit, milliseconds);
}
