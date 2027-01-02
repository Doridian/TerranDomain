#define GE3DPOINT_ASSIGN_IMPORTED
#define GERECTANGLE_ASSIGN_IMPORTED
#include "EECCEarthquake.h"

#include "../lle/GEViewport.h"
#include "../lle/GERectangle.h"
#include "../lle/GEVector.h"
#include "../lle/ErrorSystem.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"
#include "DbRows.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEContagionFunctors.h"
#include "EEContagionManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "MinMax.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"
#include "EEGameVariant.h"
#include "EEPlayer.h"

#include <algorithm>
#ifdef PORT
#include "EEAIContinentManager.h"
#include "../common/Edition.h"
#endif


EECCEarthquake::EECCEarthquake()
{
    mFirstEffect = NULL;
    mEffect = NULL;
}

EECCEarthquake::~EECCEarthquake()
{
    if (mFirstEffect != NULL)
        mFirstEffect->Dereference();
    if (mEffect != NULL)
        mEffect->Dereference();
}

bool EECCEarthquake::Slot04(EECalamity *calamity)
{
    bool result = FUN_004a9fb6(calamity);
    if (result) {
        Slot2c(calamity);
        result = true;
    }
    calamity->mBoolPlaceHolder1 = false;
    return result;
}

bool EECCEarthquake::FUN_004a9fb6(EECalamity *calamity)
{
    GERectangle area;
    GE3DPoint location;
    GE3DPoint from;
    EEComplexUnit *unit = calamity->mOriginatingUnit;

    if (unit != NULL) {
        location = calamity->mTargetLocation;
        GE2DPoint topLeft(location.GetX() - mReach, location.GetY() - mReach);
        GE2DPoint bottomRight(location.GetX() + mReach, location.GetY() + mReach);
        area.SetTopLeft(topLeft);
        area.SetBottomRight(bottomRight);
        calamity->mUnknown4 = area;
        if (unit->mComplexUnit != NULL) {
            GETransformation place(false);
            place = unit->mComplexUnit->GetLocation();
            from.SetX(place.GetX());
            from.SetY(place.GetY());
            from.SetZ(place.GetZ());
            if (EEWorld::DAT_00918300.GetEffects()->FUN_004fbc68(from, location, mFirstEffect, NULL) == 0)
                calamity->mFloatPlaceHolder2 = from.DistanceTo(location) / mFirstSpeed;
        }
    } else
        calamity->mFloatPlaceHolder2 = 0.0f;
    return true;
}

bool EECCEarthquake::FUN_004aa0af(EECalamity *calamity)
{
    GETransformation turn;
    GEVector direction;
    GEVector offset;
    GE3DPoint location;
    float angle = 6.2831855f / mCrackCount;
    bool result = FUN_004aa262(calamity);

    if (result) {
        location.Copy(calamity->mTargetLocation);
        result = true;
        for (U32 i = 0; i < (U32)mCrackCount; i++) {
            direction.SetY(gPhysicsThread->mRandom.Generate() - 0.5f + mReach);
            turn.Rotate(angle - (0.25f - gPhysicsThread->mRandom.Generate() * 0.5f) * angle, 0.0f, 0.0f);
            turn.Apply(direction, offset);
            if (FUN_004aa2c9(location, location.GetX() + offset.GetX(), location.GetY() + offset.GetY()) != 0) {
                result = false;
                break;
            }
        }
    }
    return result;
}

void EECCEarthquake::Slot28(EEPlayer *player, bool used)
{
    if (mFirstEffect != NULL)
        mFirstEffect->FUN_004d15a2(used);
    if (mEffect != NULL)
        mEffect->FUN_004d15a2(used);
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d49a6();
}

void EECCEarthquake::Slot2c(EECalamity *calamity)
{
    calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
        mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f, mSoundObject->IsLooping(), NULL));
    if (calamity->mSound != NULL)
        calamity->mSound->Dereference();
}

bool EECCEarthquake::FUN_004aa262(EECalamity *calamity)
{
    GE3DPoint location;

    location = calamity->mTargetLocation;
    GE2DPoint topLeft(location.GetX() - mReach, location.GetY() - mReach);
    GE2DPoint bottomRight(location.GetX() + mReach, location.GetY() + mReach);
    calamity->mUnknown4.Copy(GERectangle(topLeft, bottomRight));
    return true;
}

S32 EECCEarthquake::FUN_004aa2c9(const GE3DPoint &from, float x, float y)
{
    GE3DPoint to(x, y, 0.0f);
    return EEWorld::DAT_00918300.GetEffects()->FUN_004fbc68(from, to, mEffect, NULL);
}

void EECCEarthquake::Slot08(EECalamity *calamity)
{
    calamity->FUN_004a8759();
    calamity->FUN_004d9f94();
}

void EECCEarthquake::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
    mEffect->Reference();
    mFirstEffect = EEGraphicEffect::FUN_00404c83(row.field_98);
    if (mFirstEffect != NULL)
        mFirstEffect->Reference();
    mReach = mEffect->GetField_7c();
    mUnknown58 = row.field_64;
    mFirstVolume = row.field_68;
    mUnknown5c = row.field_6c;
    mVolume = row.field_70;
    mFirstSpeed = (U32)mFirstEffect->mField_8c * 0.01f;
    mFalloff = 1.0f / row.field_b4;
    mDamage = row.field_b8;
    mShake = row.field_bc;
    mShakeInterval = 1.0f / row.field_c0;
    mInterval = row.field_c4;
    mCrackCount = row.field_c8;
    KEPT seconds = (U32)mEffect->mField_8c * 0.001f;
    mSeconds = seconds;
    mSpeed = mReach / seconds;
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d4);
}

void EECCEarthquake::Slot24(EECalamity *calamity)
{
    calamity->mFloatPlaceHolder1 = 0.0f;
}

void EECCEarthquake::FUN_004aa409(EECalamity *calamity)
{
    GE3DPoint inView;
    GE3DPoint location;
    location.Copy(calamity->mTargetLocation);
    GE3DPoint middle;

    DAT_00919470.GetCameraInverse().Apply(location, inView);
    inView.SetY(0.0f);
    float distance = inView.DistanceTo(middle);
    float volume = calamity->mBoolPlaceHolder1 ? mVolume : mFirstVolume;
    KEPT least = calamity->mBoolPlaceHolder1 ? mUnknown5c : mUnknown58;
    volume = 1.0f / (distance * mFalloff + 1.0f) * volume;
    calamity->mEpicenterFactor = volume > least ? volume : least;
}

void EECCEarthquake::Slot34(EEPlayer *player)
{
    if (mFirstEffect != NULL)
        mFirstEffect->FUN_004d164b();
    if (mEffect != NULL)
        mEffect->FUN_004d164b();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
}

void EECCEarthquake::FUN_004aa4e7(EECalamity *calamity)
{
    KEPT volume = calamity->mBoolPlaceHolder1 ? mVolume : mFirstVolume;
    if (0.0f > volume)
        volume = 0.0f;
    if (1.0f < volume)
        volume = 1.0f;
    FUN_004a8874(calamity, mSoundObject, volume, 1.0f, true);
}

void EECCEarthquake::FUN_004aa52e(EECalamity *calamity, float seconds)
{
    GE3DPoint point;
    KEPT time = calamity->GetFloatPlaceHolder1() + seconds;

    if (time > mShakeInterval) {
        time -= mShakeInterval;
        float angle = gPhysicsThread->FUN_004446a5() * 6.2831855f - 3.1415927f;
        if (calamity->mEpicenterFactor >= 0.11f) {
            EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
            // once for each tick of the player's
            if (!player->mUnknownb48) {
                player->mUnknownb48 = true;
                KEPT distance = mShake * seconds;
                distance = (float)(distance * calamity->GetEpicenterFactor());
                EEWorld::DAT_00918300.mCamera.FUN_0051d56a(EEWorld::DAT_00918300.mCamera.GetProgress(), point);
                KEPT x = UMCos(angle) * distance;
                float y = point.GetY();
                point.SetX(x + point.GetX());
                point.SetY(UMSin(angle) * distance + y);
                EEWorld::DAT_00918300.mCamera.FUN_0051ec85(point, true, true);
                calamity->mUnknown20.Copy(point);
            }
        }
    }
    calamity->mFloatPlaceHolder1 = time;
}

S32 EECCEarthquake::Slot38(EECalamity *calamity, float milliseconds)
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEComplexUnit *> parts;
    GE3DPoint location;
    EEComplexUnit *source = calamity->mOriginatingUnit;
    float delay = calamity->mFloatPlaceHolder2;
    EEGraphicEffect *effect = NULL;
    S32 result = 0;
    float timeAlive = calamity->GetTimeAlive() + milliseconds;
    float seconds = milliseconds * 0.001f;
    KEPT before = calamity->GetTimeAlive() * 0.001f;
    float now = before + seconds;
    KEPT grown = (before - calamity->GetFloatPlaceHolder2()) * mSpeed;
    float reach = EE_MAX(0.0f, EE_MIN(grown, mReach));
    if (now >= delay && !calamity->mBoolPlaceHolder1) {
        FUN_004aa0af(calamity);
        calamity->mBoolPlaceHolder1 = true;
    }
    if (calamity->mBoolPlaceHolder1) {
        S32 elapsed = calamity->mIntPlaceHolder1 + URound(milliseconds);
        calamity->mIntPlaceHolder1 = elapsed;
        if (elapsed > mInterval) {
            S32 steps = elapsed / mInterval;
            S32 damage = (S32)(EEGameVariant::Get(EEWorld::DAT_00918300.mOptions.mGameVariant)->GetField_e0() * mDamage * steps);
            calamity->mIntPlaceHolder1 -= mInterval * steps;
            location.Copy(calamity->mTargetLocation);
            if (FUN_00635f39(location, reach, units) > 0) {
                for (S32 i = units.size() - 1; i >= 0; i--) {
                    EEComplexUnit *unit = units[i];
                    if (!unit->mClass->Slot54() || unit->mHitPoints <= 0)
                        continue;
#ifdef PORT
                    if (IsConquest() && source != NULL && DAT_00917bc8.HasSpace()
                        && DAT_00917bc8.GetPlanetAt(unit->mTileX, unit->mTileY)
                               != DAT_00917bc8.GetPlanetAt(source->mTileX, source->mTileY))
                        continue;
#endif
                    bool isSafe = false;
                    if (mField_d1 && unit->FUN_005ec289(3, effect)) {
                        if (effect != NULL)
                            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, effect, NULL, 0, 0, 0);
                        isSafe = true;
                    }
                    bool isPart = unit->GetIsPart();
#ifdef PORT
                    if (isSafe)
                        continue;
#endif
                    if (isSafe && !isPart)
                        continue;
                    // a wall is hurt once, and even if there's an effect against it
                    if (isPart) {
                        if (std::find(parts.begin(), parts.end(), unit->GetFirstPart()) == parts.end())
                            parts.push_back(unit->GetFirstPart());
                        else
                            continue;
                    }
                    unit->FUN_006172bc(source, damage, calamity->mPlayerNumber, mField_d1 ? 2 : 3);
                }
            }
        }
    }
    FUN_004aa409(calamity);
    FUN_004aa52e(calamity, seconds);
    FUN_004aa4e7(calamity);
    calamity->mTimeAlive = timeAlive;
    if (delay + mSeconds < now)
        result = kCalamityIsOver;
    return result;
}

bool EECCEarthquake::Slot4c(EEComplexUnit *unit, S32 x, S32 y)
{
#ifdef PORT
    // it stays on one planet. aoc:004b0da5
    if (IsConquest() && DAT_00917bc8.HasSpace() && EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetIsValidTile(x, y)
        && DAT_00917bc8.GetPlanetAt(unit->mTileX, unit->mTileY) != DAT_00917bc8.GetPlanetAt(x, y))
        return false;
#endif
    return EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetIsValidTile(x, y);
}
