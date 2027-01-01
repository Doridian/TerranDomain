#define U2DPOINT_INLINE
#include "EEEMStorm.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "EEAIAStarBoundedPathGoal.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIGraphPathGoalModifiers.h"
#include "EEAIHill.h"
#include "EEAutoPathRequest.h"
#include "EEE3DStorm.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EETown.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "Passable.h"
#include "RTSTile.h"

#include <algorithm>

UString EEEMStorm::DAT_00913380("Storm-Data");
UString EEEnvironmentManager::DAT_00913368("Environment-Data");

static GEColor DAT_00913358(1.0f, 1.0f, 1.0f);
static GEColor DAT_00913348(0.679f, 0.726f, 0.8f);
static GEColor DAT_00913338(0.273f, 0.343f, 0.457f);

// (our names)
const U32 kEffectRain = 84;
const U32 kEffectSnow = 172;
const float kRestTime = 15000.0f;                   // milliseconds
const float kDay = 24.0f;                           // hours
const float kNoon = 12.0f;

// (our names)
// more tiles on every side, but not over the edges of the map
#define LARGER(left, right) ((left) > (right) ? (left) : (right))
#define SMALLER(left, right) ((left) < (right) ? (left) : (right))
#define GROW_ON_MAP(area, amount) \
    (area).SetTop(LARGER((area).GetTop() - (amount), 0)); \
    (area).SetLeft(LARGER((area).GetLeft() - (amount), 0)); \
    (area).SetRight(SMALLER((area).GetRight() + (amount), (S32)EEWorld::DAT_00918300.GetMap()->mSize)); \
    (area).SetBottom(SMALLER((area).GetBottom() + (amount), (S32)EEWorld::DAT_00918300.GetMap()->mSize))

UWideString FUN_0052306d(S32 kind)
{
    UWideString name;

    switch (kind) {
    case kStormNone:
        name += "Unknown";
        break;
    case kStormRain:
        name += "Rain";
        break;
    case kStormSnow:
        name += "Snow";
        break;
    case kStormHurricane:
        name += "Hurricane";
        break;
    case kStormBlizzard:
        name += "Blizzard";
        break;
    case 5:
        name += "PlaceHolder1";
        break;
    case 6:
        name += "PlaceHolder2";
        break;
    case 7:
        name += "PlaceHolder3";
        break;
    case 8:
        name += "PlaceHolder4";
        break;
    default:
        name = "Type Not defined";
        break;
    }
    return name;
}

EEEMStorm::EEEMStorm(S32 kind, EEEnvironmentManager *manager)
    : mManager(manager), mWantedStrength(1.0f), mStrength(1.0f)
{
    mEffect = NULL;
    mRequest = NULL;
    mStep = 0.02f;
    mKind = kind;
    mState = kStormNew;
    mNextTime = 0;
    mIsHeavy = mKind == kStormHurricane || mKind == kStormBlizzard;
    mEndTime = (U32)-1;
    mName = FUN_0052306d(kind);
    if (kind != kStormNone)
        FUN_00523211();
}

EEEMStorm::~EEEMStorm()
{
    FUN_00523c99();
}

// It goes to a town of any player's, or to the largest continent. Rain comes from
// the largest water, snow from any land or from a hill.
void EEEMStorm::FUN_00523211()
{
    std::vector<U2DPoint<S32> > way;
    std::vector<U2DPoint<S32> > tiles;
    U2DRectangle<S32> bounds;
    EEGraphicEffect *graphic = NULL;
    EEAIBPGModifierStormShaper *shaper = new EEAIBPGModifierStormShaper;
    U32 id = 0;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(
        gPhysicsThread->FUN_005531c2(1, EEWorld::DAT_00918300.mPlayerCount - 1));
    EEAIArea *area = NULL;

    if (player != NULL && player->mTowns.size() > 0)
        area = player->GetTown(gPhysicsThread->FUN_005531c2(0, player->FUN_0040dcce() - 1));
    if (area != NULL)
        mTo = area->FUN_004115b4();
    else {
        area = DAT_00917bc8.GetContinent(DAT_00917bc8.FUN_00425db0(kContinentLand));
        if (area == NULL)
            area = DAT_00917bc8.GetContinent(DAT_00917bc8.FUN_00425db0(0));
        mTo = area->FUN_004115b4();
    }

    area = NULL;
    if (GetIsRain()) {
        area = DAT_00917bc8.GetContinent(DAT_00917bc8.FUN_00425db0(kContinentWater));
        if (area != NULL)
            mFrom = area->FUN_004115b4();
    } else if (GetIsSnow()) {
        if (gPhysicsThread->FUN_004446a5() <= 0.5f) {
            area = dynamic_cast<EEAIContinent *>(
                (EEAIArea *)DAT_00917bc8.FUN_00426168(kContinentCliff, gPhysicsThread->mRandom));
            if (area != NULL)
                mFrom = area->FUN_004115b4();
        } else {
            area = dynamic_cast<EEAIHill *>(DAT_00917bc8.FUN_004260bb(7, gPhysicsThread->mRandom, 0));
            if (area != NULL)
                mFrom = area->FUN_004115b4();
        }
    }
    if (area == NULL)
        mFrom = DAT_00917bc8.GetContinent(DAT_00917bc8.FUN_00425db0(0))->FUN_004115b4();

    shaper->mInner.SetTopLeft(mFrom);
    shaper->mInner.SetBottomRight(mFrom);
    GROW_ON_MAP(shaper->mInner, 4);
    shaper->mOuter = shaper->mInner;
    GROW_ON_MAP(shaper->mOuter, 4);
    shaper->mMost = gPhysicsThread->FUN_005531c2(45, 135);
    shaper->mIsRain = GetIsRain();
    shaper->mIsSnow = GetIsSnow();

    bounds.SetTopLeft(mFrom);
    bounds.SetBottomRight(mFrom);
    GROW_ON_MAP(bounds, 30);
    DAT_00917d00.FUN_004a189c(NULL, EEWorld::DAT_00918300.GetMap(), mFrom, mTo, bounds, way, kSearchBounded, 110, shaper, &tiles);
#ifdef PORT                                     // from a place to itself: too small to stay, but it has to be somewhere
    if (tiles.empty())
        tiles.push_back(mFrom);
#endif
    if (GetIsRain())
        graphic = EEGraphicEffect::FUN_00404c83(kEffectRain);
    else if (GetIsSnow())
        graphic = EEGraphicEffect::FUN_00404c83(kEffectSnow);
    EEWorld::DAT_00918300.GetEffects()->FUN_004fbd2a(tiles, graphic, &id);
    mEffect = dynamic_cast<EEE3DStorm *>(EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(id));
    mEffect->Reference();
    mEffect->FUN_004f1a85(mArea);
    mEffect->mStays = true;
    shaper->Dereference();
    FUN_005239fc();
}

// EEAIBPGModifierStormShaper

EEAIBPGModifierStormShaper::EEAIBPGModifierStormShaper()
{
    mCount = 0;
    mMost = 0;
    mReach = 64;
    mIsRain = false;
    mIsSnow = false;
}

bool EEAIBPGModifierStormShaper::FUN_00414b9b(EEAIAStarNode *node)
{
    return node == NULL || mCount >= mMost;
}

U32 EEAIBPGModifierStormShaper::FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
    U32 cost = 40;

    if (tile != NULL) {
        if (mIsSnow) {
            if (tile->mTerrainType == kTerrainCliff || DAT_00917bc8.FUN_00425d38(U2DPoint<S32>(x, y)) != NULL)
                cost = 1;
            else if (tile->mTerrainType != kTerrainDeepWater)
                cost = 5;
        } else if (mIsRain) {
            if (tile->GetIsFlat())
                cost = 1;
        }
    }
    return cost;
}

bool EEAIBPGModifierStormShaper::FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd)
{
    U2DPoint<S32> at(x, y);
    bool isSo = false;

    if (tile != NULL) {
        if (mInner.FUN_0040ddc6(at))
            isSo = true;
        else if (mOuter.FUN_0040ddc6(at))
            isSo = !(gPhysicsThread->mRandom.Generate() > 0.83f);
        else if (at.DistanceToSquared(mBoundedGoal->mStart) <= mReach)
            isSo = !(gPhysicsThread->mRandom.Generate() > 0.685f);
        else
            isSo = !(gPhysicsThread->mRandom.Generate() > 0.2325f);
    }
    return isSo;
}

// EEEMStorm

void EEEMStorm::FUN_005237d1()
{
    KEPT step = mStrength != 0.0f ? mStep * mStrength : 0.15f;
    KEPT strength = step + mStrength;

    if (strength > mWantedStrength)
        strength = mWantedStrength;
    FUN_00523c50(strength);
}

void EEEMStorm::FUN_00523807()
{
    KEPT strength = mStrength - mStep * mStrength;

    if (strength < mWantedStrength)
        strength = mWantedStrength;
    if (strength <= 0.005f)
        strength = 0.0f;
    FUN_00523c50(strength);
}

bool EEEMStorm::FUN_00523836() const
{
    return mEffect == NULL || mState == kStormEnded;
}

S32 EEEMStorm::Slot04(U32 major, U32 minor, FSFile *file)
{
    U32 count = 0;
    U32 id = EEEMStorm::DAT_0082c75c;
    S32 result = file->Read(count);

    if (result == keseOK) {
        mWay.resize(count);
        for (U32 i = 0; i < count; i++)
            if (result == keseOK)
                result = mWay[i].Load(*file);
    }
    if (result == keseOK) {
        mArea.Load(*file);
        mFrom.Load(*file);
        mTo.Load(*file);
        mArea.Load(*file);
        result = file->Read(id);
        mEffect = (EEE3DStorm *)id;
    }
    if (result == keseOK)
        result = file->Read(mWantedStrength);
    if (result == keseOK)
        result = file->Read(mStrength);
    if (result == keseOK)
        result = file->Read(mStep);
    if (result == keseOK)
        result = file->Read(mKind);
    if (result == keseOK)
        result = file->Read(mState);
    if (result == keseOK)
        result = file->Read(mNextTime);
    if (result == keseOK)
        result = file->Read(mIsHeavy);
    if (result == keseOK)
        result = file->Read(mEndTime);
    return keseOK;
}

S32 EEEMStorm::Slot08()
{
    S32 result = keseOK;

    U32 id = (U32)mEffect;

    mEffect = dynamic_cast<EEE3DStorm *>(EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(id));
    if (mEffect != NULL)
        mEffect->Reference();
    else {
        mEffect = NULL;
        result = 9;
    }
    if (mWay.empty() && mEffect != NULL)
        mEffect->mStays = false;
    mName = FUN_0052306d(mKind);
    if (mState == kStormSearches)
        mState = kStormLoaded;
    return result;
}

void EEEMStorm::FUN_005239fc()
{
    Passable_0061e60c passable;
    EEAIGraphPathGoalModifierBase *modifier;

    passable.SetAll();
    if (mRequest != NULL) {
        DAT_00917d00.FUN_004a351e(mRequest);
        mRequest->Dereference();
        mRequest = NULL;
    }
    switch (mKind) {
    case kStormRain:
    case kStormHurricane:
        modifier = new EEAIGPGModifierStormRoutePlannerRain;
        break;
    default:
        modifier = new EEAIGPGModifierStormRoutePlannerSnow;
        break;
    }
    mRequest = DAT_00917d00.FUN_004a15e7(0, mFrom, mTo, passable, kSearchLand, 500, modifier, false);
    mState = kStormSearches;
    if (modifier != NULL)
        modifier->Dereference();
}

void EEEMStorm::FUN_00523ac5()
{
    mWay = mRequest->mWay;
    mState = kStormMoves;
    std::reverse(mWay.begin(), mWay.end());
    mRequest->Dereference();
    mRequest = NULL;
}

S32 EEEMStorm::Slot0c(U32 major, U32 minor, FSFile *file)
{
    U32 count = mWay.size();
    S32 result = file->Write(count);

    if (result == keseOK)
        for (U32 i = 0; i < count; i++)
            if (result == keseOK)
                result = mWay[i].Save(*file);
    if (result == keseOK) {
        mArea.Save(*file);
        mFrom.Save(*file);
        mTo.Save(*file);
        mArea.Save(*file);

        U32 id = mEffect->GetID();

        result = file->Write(id);
    }
    if (result == keseOK)
        result = file->Write(mWantedStrength);
    if (result == keseOK)
        result = file->Write(mStrength);
    if (result == keseOK)
        result = file->Write(mStep);
    if (result == keseOK)
        result = file->Write(mKind);
    if (result == keseOK)
        result = file->Write(mState);
    if (result == keseOK)
        result = file->Write(mNextTime);
    if (result == keseOK)
        result = file->Write(mIsHeavy);
    if (result == keseOK)
        result = file->Write(mEndTime);
    return keseOK;
}

void EEEMStorm::FUN_00523c50(PASSED strength)
{
    mStrength = strength;
    strength = mStrength;
    if (mEffect != NULL)
        mEffect->SetAmount(strength);
}

void EEEMStorm::FUN_00523c6b(PASSED strength)
{
    if (!(strength > 2.0f)) {
        if (strength < 0.0f)
            strength = 0.0f;
    } else
        strength = 2.0f;
    mWantedStrength = strength;
}

void EEEMStorm::FUN_00523c99()
{
    if (mRequest != NULL) {
        DAT_00917d00.FUN_004a351e(mRequest);
        mRequest->Dereference();
        mRequest = NULL;
    }
    if (mEffect != NULL) {
        mEffect->mStays = false;
        mEffect->mAge = (KEPT)mEffect->mDuration;
        mEffect->FUN_004fcad3();
        mEffect = NULL;
    }
}

// The hour is always 10, so heavy ones are no heavier: what's left of weather that
// went with the time of day.
void EEEMStorm::FUN_00523cf6(U32 time)
{
    KEPT hour = 10.0f;
    float strength = 0.4f;
#ifdef PORT
    if (GetIsHeavy() && (EEWorld::DAT_00918300.mOptions.mDifficultyLevel & kRuleWeather) != 0)
        strength = 0.8f;
#endif

    if (hour > kNoon) {
        if (hour < kDay) {
            double part = (KEPT)(hour / kDay);

            strength = (KEPT)((!GetIsHeavy() ? 1.0f : 2.0f) * part);
        } else
            strength = mKind != kStormBlizzard && mKind != kStormHurricane ? 1.0f : 2.0f;
    }
    switch (mState) {
    case kStormSearches:
        if (mRequest != NULL) {
            if (mRequest->mIsDone)
                FUN_00523ac5();
        } else
            mState = kStormMoves;
        break;
    case kStormMoves:
        if (mNextTime <= time) {
            if (mWay.size() > 0) {
                if (mEffect->GetCenter().DistanceToSquared(mWay.back()) <= 9)
                    mWay.pop_back();
                if (mWay.size() > 0)
                    mEffect->FUN_004f1623(mWay.back(), mArea);
                else
                    mEffect->FUN_004f1623(mTo, mArea);
            }
            if (mEffect->mCenter.DistanceToSquared(mTo) <= 9) {
                mState = kStormArrived;
                mNextTime = URound(gPhysicsThread->FUN_005531a8(kRestTime, 45000.0f) * EEWorld::DAT_00918300.GetGameSpeed()) + time;
            } else {
                if (gPhysicsThread->mRandom.Generate() <= 0.25f)
                    mState = kStormRests;
                mNextTime = URound(EEWorld::DAT_00918300.GetGameSpeed() * kRestTime) + time;
            }
        }
        if (mEffect->mTiles.size() < 45)
            mState = kStormEnds;
        break;
    case kStormRests:
        if (gPhysicsThread->mRandom.Generate() <= 0.4f)
            mState = kStormMoves;
        mNextTime = URound(EEWorld::DAT_00918300.GetGameSpeed() * kRestTime) + time;
        break;
    case kStormEnds:
        strength = 0.0f;
        mState = kStormEnded;
        break;
    case kStormEnded:
        strength = 0.0f;
        mEffect->mAge = (KEPT)mEffect->mDuration;
        break;
    case kStormArrived:
        if (mNextTime <= time)
            mState = kStormEnds;
        break;
    case kStormLoaded:
        FUN_005239fc();
        mState = kStormSearches;
        break;
    }
#ifdef PORT                                     // or it would end anew each time, and never be gone
    if (mEndTime <= time && mState != kStormEnded) {
#else
    if (mEndTime <= time) {
#endif
        if (mKind == kStormRain || mKind == kStormHurricane)
            mManager->mColor = DAT_00913358;
        mState = kStormEnds;
    }
    FUN_00523c6b(strength);
    if (mStrength < mWantedStrength)
        FUN_005237d1();
    else if (mStrength > mWantedStrength)
        FUN_00523807();
}

const U32 EEEMStorm::DAT_0082c75c = 0;
