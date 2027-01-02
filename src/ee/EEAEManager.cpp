#include "EEAEManager.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UMath.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEAECloaking.h"
#include "EEAEEconomy.h"
#include "EEAEHealing.h"
#include "EEAEImmunity.h"
#include "EEAEMorale.h"
#include "EEAEMoraleFromBuildings.h"
#include "EEAEMoraleFromMilitaryHeroes.h"
#include "EEComplexUnit.h"
#include "EEUnitAreaEffectList.h"
#include "EEUUUnitFunctor.h"
#include "UnitsInArea.h"

#include <string.h>

// These are named by RTTI.
class ApplyGeneratedEffectsToOthersFunctor : public EEUUUnitFunctor {
public:
    virtual void FUN_0055c02a(EEComplexUnit *unit) { unit->FUN_005ec018(); }
};

class ClearAreaEffectsFunctor : public EEUUUnitFunctor {
public:
    virtual void FUN_0055c02a(EEComplexUnit *unit) { unit->FUN_005e948a(); }
};

class RebuildAreaEffectRegionListFunctor : public EEUUUnitFunctor {
public:
    RebuildAreaEffectRegionListFunctor(UReferenceContainer<EEAreaEffect *> *effects);
    virtual void FUN_0055c02a(EEComplexUnit *unit)
    {
        if (unit->mUnknown340) {
            for (std::vector<EEAreaEffect *>::iterator effect = unit->mUnknowne4.mItems.begin();
                 effect != unit->mUnknowne4.mItems.end(); ++effect)
                mEffects->Add(*effect);
        }
    }

    UReferenceContainer<EEAreaEffect *> *mEffects;
};

class RemoveRedundantAreaEffectsFunctor : public EEUUUnitFunctor {
public:
    virtual void FUN_0055c02a(EEComplexUnit *unit) { unit->mUnknownf8.FUN_00664edb(); }
};

class UpdateGeneratedAreaEffectsFunctor : public EEUUUnitFunctor {
public:
    UpdateGeneratedAreaEffectsFunctor(float milliseconds) : mMilliseconds(milliseconds) {}
    virtual void FUN_0055c02a(EEComplexUnit *unit) { unit->FUN_005f133d((U32)mMilliseconds); }

    float mMilliseconds;
};

class UpdateAffectedByAreaEffectsFunctor : public EEUUUnitFunctor {
public:
    UpdateAffectedByAreaEffectsFunctor(float milliseconds) : mMilliseconds(milliseconds) {}
    virtual void FUN_0055c02a(EEComplexUnit *unit) { unit->mUnknownf8.FUN_00664f83(unit, mMilliseconds); }

    float mMilliseconds;
};

// (our name)
struct IsAlive {
    bool operator()(EEComplexUnit *unit) const { return unit->mHitPoints > 0; }
};

EEAEManager::EEAEManager()
{
}

EEAEManager::~EEAEManager()
{
    FUN_00663d5a();
}

void EEAEManager::FUN_0066379c()
{
    ApplyGeneratedEffectsToOthersFunctor functor;
    FUN_00630913(&functor);
}

void EEAEManager::FUN_006637b3(float reach, const GE2DPoint &at, U32 player, EEUnitAreaEffectList &effects,
                               EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *> units;
    GE2DPoint center;
    center = at;
    S32 bottom = UMFloor(center.GetY() + reach);
    S32 right = UMFloor(center.GetX() + reach);
    S32 top = UMFloor(center.GetY() - reach);
    S32 left = UMFloor(center.GetX() - reach);
    U2DRectangle<S32> area;

    area.SetTop(top);
    area.SetLeft(left);
    area.SetBottom(bottom);
    area.SetRight(right);
    FUN_00488b73(area, units, IsAlive(), true);
    for (std::vector<EEAreaEffect *>::iterator item = effects.begin(); item != effects.end(); ++item) {
        EEAreaEffect *effect = *item;
#ifdef PORT
        if (effect->mUnit != NULL && IsHacked(effect->mUnit))
            continue;
#endif
        U32 count = units.size();
        for (U32 i = 0; i < count; i++) {
            EEComplexUnit *other = units[i]->mComplexUnit;
            // who heals doesn't heal itself
            if (effect->FUN_006648a8(player, other, at)
                && (other != unit || effect->mTemplate->mKind != kAreaEffectHealing)) {
                other->mUnknownf8.FUN_00664def(effect);
                effect->FUN_0066353e(other);
                if (effect->mTemplate->mKind == kAreaEffectHealing)
                    effect->FUN_006648cc(other);
            }
        }
    }
}

void EEAEManager::FUN_0066393e()
{
    ClearAreaEffectsFunctor functor;
    FUN_00630913(&functor);
}

void EEAEManager::FUN_00663955()
{
    mActive.Clear();
}

S32 EEAEManager::FUN_0066396a(FSFileSpec &file)
{
    EEAreaEffectTemplate *areaEffect = NULL;
    U32 count = 0;
    S32 result;
    U32 read;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            DbAreaEffectRow row;

            memset(&row, 0, sizeof(row));
            result = DbReadRow(file, row, read);
            if (row.index > 0) {
                areaEffect = new EEAreaEffectTemplate();
                if (!areaEffect->FUN_00664c71(row)) {
                    ESDebugOut("Error reading area effect template %s...fix me in EEAEManager.cpp!\n", row.name);
                    result = 3;
                }
            } else {
                areaEffect = NULL;
            }
            mAreaEffects.push_back(areaEffect);
        }
    }
    file.Close();
    return result;
}

EEAreaEffect *EEAEManager::FUN_00663a5f(U32 index, EEComplexUnit *unit)
{
    EEAreaEffect *effect = NULL;

    if (index < mAreaEffects.size()) {
        EEAreaEffectTemplate *areaEffect = mAreaEffects[index];

        switch (areaEffect->mKind) {
        case kAreaEffectHealing:
            effect = new EEAEHealing(areaEffect);
            break;
        case kAreaEffectMorale:
            effect = new EEAEMorale(areaEffect);
            break;
        case kAreaEffectCalamityImmunity:
            effect = new EEAECalamityImmunity(areaEffect);
            break;
        case kAreaEffectConversionImmunity:
            effect = new EEAEConversionImmunity(areaEffect);
            break;
        case kAreaEffectMoraleFromBuildings:
            effect = new EEAEMoraleFromBuildings(areaEffect);
            break;
        case kAreaEffectMoraleFromMilitaryHeroes:
            effect = new EEAEMoraleFromMilitaryHeroes(areaEffect);
            break;
        case kAreaEffectEconomyFromUnits:
            effect = new EEAEEconomyFromUnits(areaEffect);
            break;
        case kAreaEffectCloaking:
            effect = new EEAECloaking(areaEffect);
            break;
        }
        if (effect != NULL) {
            effect->FUN_0066498f(unit);
            effect->mPlayer = unit->GetPlayer()->mPlayerNumber;
        }
    }
    return effect;
}

bool EEAEManager::FUN_00663bc8(S32 kind, float x, float y, U32 player, bool isAgainst,
                               UReferenceContainer<EEAreaEffect *> *but)
{
    GE2DPoint point(x, y);
    bool result = false;

    for (std::vector<EEAreaEffect *>::iterator item = mActive.begin(); item != mActive.end(); ++item) {
        EEAreaEffect *effect = *item;

#ifdef PORT
        if (effect->mUnit != NULL && IsHacked(effect->mUnit))
            continue;
#endif
        if (but != NULL) {
            std::vector<EEAreaEffect *>::iterator last = but->mItems.end();
            std::vector<EEAreaEffect *>::iterator listed = but->mItems.begin();
            while (true) {
                if (listed == last)
                    break;
                if (*listed == effect)
                    break;
                ++listed;
            }
            if (listed != last)
                continue;
        }
        if ((!isAgainst || effect->Slot20()) && effect->mTemplate->mKind == kind
            && (!isAgainst ? effect->mTemplate->FUN_00664a89(effect->mPlayer, player)
                           : effect->mTemplate->FUN_00664af7(effect->mPlayer, player))
            && effect->mTemplate->FUN_00664be9(point, effect->mLocation, effect->FUN_0066409a())) {
            result = true;
            break;
        }
    }
    return result;
}

bool EEAEManager::FUN_00663c7b(S32 kind, S32 x, S32 y, U32 player, bool isAgainst)
{
    return FUN_00663bc8(kind, (KEPT)x, (KEPT)y, player, isAgainst, NULL);
}

bool EEAEManager::FUN_00663ca0(S32 kind, S32 x, S32 y, U32 player)
{
    return FUN_00663c7b(kind, x, y, player, false);
}

bool EEAEManager::FUN_00663cba(S32 kind, S32 x, S32 y, U32 player)
{
    return FUN_00663c7b(kind, x, y, player, true);
}

void EEAEManager::FUN_00663cd4(U32 index)
{
    if (index < mAreaEffects.size() && mAreaEffects[index] != NULL)
        mAreaEffects[index]->FUN_00664d93(false);
}

void EEAEManager::FUN_00663cff()
{
    RebuildAreaEffectRegionListFunctor functor(&mActive);
    FUN_00630913(&functor);
}

RebuildAreaEffectRegionListFunctor::RebuildAreaEffectRegionListFunctor(UReferenceContainer<EEAreaEffect *> *effects)
{
    mEffects = effects;
    mEffects->Clear();
}

void EEAEManager::FUN_00663d43()
{
    RemoveRedundantAreaEffectsFunctor functor;
    FUN_00630913(&functor);
}

void EEAEManager::FUN_00663d5a()
{
    for (std::vector<EEAreaEffectTemplate *>::iterator areaEffect = mAreaEffects.begin();
         areaEffect != mAreaEffects.end(); ++areaEffect) {
        if (*areaEffect != NULL)
            (*areaEffect)->Dereference();
    }
    mAreaEffects.clear();
    mActive.Clear();
}

void EEAEManager::FUN_00663d94(U32 index)
{
    if (index < mAreaEffects.size() && mAreaEffects[index] != NULL)
        mAreaEffects[index]->FUN_00664dc6();
}

void EEAEManager::FUN_00663dbd(float milliseconds)
{
    FUN_0066393e();
    FUN_0066379c();
    FUN_00663d43();
    FUN_00663dfc(milliseconds);
    FUN_00663cff();
    FUN_00663e1c(milliseconds);
}

void EEAEManager::FUN_00663dfc(float milliseconds)
{
    UpdateGeneratedAreaEffectsFunctor functor(milliseconds);
    FUN_00630913(&functor);
}

void EEAEManager::FUN_00663e1c(float milliseconds)
{
    UpdateAffectedByAreaEffectsFunctor functor(milliseconds);
    FUN_00630913(&functor);
}

KEPT EEAreaEffect::FUN_0066409a() const
{
    return mUnit != NULL ? mUnit->GetUpgrade()->GetUnknown84() : 1.0f;
}
