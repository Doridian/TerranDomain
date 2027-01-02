#include "EEEDamagedEffect.h"

#include "../lle/FSFile.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "ModelPoints.h"
#ifdef PORT
#include "../common/Edition.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#endif

UString EEEDamagedEffect::DAT_008d25f8("EEEDamagedEffect-Data");

EEEDamagedEffect::EEEDamagedEffect(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2668, kEffectDamaged, false)
{
}

EEEDamagedEffect::EEEDamagedEffect() : EEEffect2D(DAT_008d2668, kEffectDamaged, false)
{
}

EEEDamagedEffect::~EEEDamagedEffect()
{
}

S32 EEEDamagedEffect::FUN_004f8512(List *lists)
{
    return kEffectNotSeen;
}

S32 EEEDamagedEffect::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    U32 count;
    bool hasOther;
    U32 effect;

    EEEffect2D::FUN_004f8d38(major, minor, file);

    S32 result = file->Read(hasOther);

    if (result == keseOK) {
        result = file->Read(count);
        if (result == keseOK) {
            for (U32 i = 0; i < count && result == keseOK; i++) {
                result = file->Read(effect);
                if (result == keseOK) {
                    mEffects.push_back(effect);
                    if (hasOther) {
                        result = file->Read(effect);
                        if (result == keseOK)
                            mOtherEffects.push_back(effect);
                    }
                }
            }
        }
    }
#ifdef PORT
    if (result == keseOK && (major != 0 || minor > 248))
        result = file->Read(mEnds);
#endif
    return result;
}

S32 EEEDamagedEffect::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mEffect->mField_a0.mEffect != NULL);

    if (result != keseOK)
        return result;

    result = file->Write((U32)mEffects.size());
    if (result != keseOK)
        return result;
    for (U32 i = 0; i < mEffects.size(); i++) {
        result = file->Write(mEffects[i]);
        if (result != keseOK)
            return result;
        if (mEffect->mField_a0.mEffect != NULL) {
            result = file->Write(mOtherEffects[i]);
            if (result != keseOK)
                return result;
        }
    }
#ifdef PORT
    if (major != 0 || minor > 248)
        result = file->Write(mEnds);
#endif
    return result;
}

S32 EEEDamagedEffect::Slot4c()
{
    EEUnit *unit = mUnit;
    ModelPoints_00570597 *points;
    U32 effect;

#ifdef PORT
    if (mEnds) {
        for (; !mEffects.empty(); mEffects.pop_back())
            EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(mEffects.back());
        for (; !mOtherEffects.empty(); mOtherEffects.pop_back())
            EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(mOtherEffects.back());
        return kEffectIsOver;
    }
#endif
    if (unit != NULL) {
        if (unit->mLink != NULL)
            while (unit->mComplexUnit->mUnknown1cc != NULL)
                unit = unit->mComplexUnit->mUnknown1cc;
        if (unit->mLink != NULL) {
            S32 tag = mEffect->mField_9c.mEffect->mField_70;
            S32 animation = unit->mComplexUnit->mAnimation;

            points = unit->FUN_006178fb()->FUN_004d291f(animation, tag);
        }
        else
            points = unit->FUN_006178fb()->FUN_004d291f(0, mEffect->mField_9c.mEffect->mField_70);

        U32 places = points != NULL ? points->GetCount() : 1;
        S32 hitPoints = unit->mHitPoints;
        KEPT left = (KEPT)hitPoints / unit->mUpgrade->mHitPoints;
        U32 count;

        if (left > mEffect->GetField_b0() || hitPoints <= 0)
            count = 0;
        else
            count = UMCeilUnsigned((1.0f - 1.0f / mEffect->GetField_b0() * left) * places);

        S32 more = count - mEffects.size();
#ifdef PORT
        if (IsConquest()) {
            EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();

            if (count == 0 && mEffect->GetField_b0() < 1.0f)
                mEnds = true;
            if (unit->mLink != NULL && unit->mComplexUnit->IsHidden() && unit->GetPlayer() != own
                && own->mIsEnemy[unit->GetPlayer()->GetPlayerNumber()])
                more = -(S32)mEffects.size();
        }
#endif

        if (more != 0) {
            if (more > 0) {
                do {
                    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(mUnit, mEffect->mField_9c.mEffect, &effect, 0,
                                                                     mEffects.size(), 0);
                    mEffects.push_back(effect);
                    if (mEffect->mField_a0.mEffect != NULL) {
                        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(mUnit, mEffect->mField_a0.mEffect, &effect, 0,
                                                                         mOtherEffects.size(), 0);
                        mOtherEffects.push_back(effect);
                    }
                    more--;
                } while (more > 0);
            } else {
                do {
                    EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(mEffects.back());
                    mEffects.pop_back();
                    if (mEffect->mField_a0.mEffect != NULL) {
                        EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(mOtherEffects.back());
                        mOtherEffects.pop_back();
                    }
                    more++;
                } while (more < 0);
            }
        }
    }
    return keseOK;
}
