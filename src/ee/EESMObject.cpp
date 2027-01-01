// "Scenario Manager\EESMObject.cpp" by the order of .text; the name is the class's.
#define U2DPOINT_INLINE
#include "EESMObject.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "../lle/UResourceFile.h"
#include "EEScenarioManager.h"
#include "EESMCondition.h"
#include "EESMEffect.h"
#include "EEHerd.h"
#include "EEUGLoadGarrison.h"
#include "UnitAIWords.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EESMArea.h"
#include "EESMPlaces.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

#include <algorithm>

const U32 kNameNoObject = 13001;        // a string of Language.dll (our name)

// What an object's mType can mean, besides 0 for any (our names)
#ifdef PORT
// The Art of Conquest has an epoch and three families more, and what follows moves up
#define kTypeLastEpoch (U32)kEpochCount
#define kTypeFirstFamily (kTypeLastEpoch + 1)
#define kTypeLastFamily (kTypeLastEpoch + kNumFamilies)
#define kTypeFirstKind (kTypeLastFamily + 1)
#define kTypeLastKind (kTypeLastFamily + 41)
#define kTypeFirstSet (kTypeLastKind + 1)
#else
enum {
    kTypeLastEpoch = 14,                // 1 for the first epoch
    kTypeFirstFamily = 15,              // rows of dbfamily
    kTypeLastFamily = 71,
    kTypeFirstKind = 72,                // field_224 of dbobjects
    kTypeLastKind = 112,
    kTypeFirstSet = 113                 // rows of dbunitset
};
#endif

// A unit's own number in percent of what it can be at most: 100 if that's nothing
#define SET_PERCENT(value, most)                          \
    if ((most) > 0.0f) {                                  \
        if ((value) != 0) {                               \
            if ((value) != (S32)(most))                   \
                (value) = (value) * 100.0f / (most);      \
            else                                          \
                (value) = 100;                            \
        }                                                 \
    } else                                                \
        (value) = 100

// Whether a tile is outside of a rectangle: never, the four tests should be joined by "or" (docs/BUGS.md)
#define IS_OUTSIDE(rectangle, x, y)                                                 \
    ((KEPT)(x) < (rectangle).GetLeft() && (KEPT)(x) > (rectangle).GetRight()      \
     && (KEPT)(y) < (rectangle).GetTop() && (KEPT)(y) > (rectangle).GetBottom())

// FUN_005b80ff's: a number of a class's upgrade, and by how much it changes
#define GET_CHANGE(field)                                                                     \
    if (isInPercent)                                                                          \
        amount = URound((KEPT)upgrade->mUnitClass->field * (S32)number * 0.01f);             \
    change.mUnknown14c = amount;                                                              \
    if (!isAdded)                                                                             \
    amount = -amount

#define ADD_WHOLE(field)                                                                      \
    amount += upgrade->field;                                                                 \
    if (amount < 0)                                                                           \
        amount = 0;                                                                           \
    upgrade->field = amount

#define CHANGE_WHOLE(field) GET_CHANGE(field); ADD_WHOLE(field)

#define CHANGE_NUMBER(field)                                                                  \
    if (isInPercent)                                                                          \
        amount = URound((KEPT)(field) * (S32)number * 0.01f);                                \
    change.mUnknown14c = amount;                                                              \
    value = amount;                                                                           \
    if (!isAdded)                                                                             \
    value = -value

const float kLeastSpeed = 0.0001f;      // (our name)

EESMObject::EESMObject()
{
    gResource->GetString(kNameNoObject, mName);
    mUnits.clear();
    mPlayers = 7;
    mUnknown60 = 7;
    mType = 0;
    mDbObject = 0;
    mInArea = 0;
    mIsNear = 0;
    mInRange = 0;
    mUnknown74 = 0;
    mUnknown78 = 0;
    mUnknown7c = 0;
    mArea = 0;
    mDistance = 0;
    mAmongObject = 0;
    mNearObject = 0;
    mProperty = 0;
    mRangeFrom = 0;
    mRangeTo = 0;
    mUnknown58 = 0;
    mUnknown5c = 0;
    mInPercent = false;
    mID = 0;
    mUnknown80 = true;
    mCountFrom = 1;
    mCountTo = 1;
    mUnknown81 = true;
}

EESMObject::~EESMObject()
{
}

bool EESMObject::FUN_005b58a3(U32 unitClass)
{
    bool result;

    if (mDbObject != 0)
        result = mDbObject == unitClass;
    else
        result = EEUnitClass::DAT_009418a0[unitClass]->mField_318;
    if (result) {
        EEUnitClass *other = EEUnitClass::DAT_009418a0[unitClass];
        if (other != NULL) {
            if (other->mClassType != 9 && other->mClassType != 11 && other->mClassType != 12 && other->mClassType != 20
                && !DAT_00917570.FUN_004a7618(other->mClassType, 0x79)) {
                if (mType == 0) {
                    result = true;
                } else if (mType <= kTypeLastEpoch) {
                    result = mType == other->mEpoch + 1;
                } else if (mType <= kTypeLastFamily) {
                    result = mType - kTypeFirstFamily == other->mFamily;
                } else if (mType <= kTypeLastKind) {
                    result = mType - kTypeFirstKind == other->mField_224;
                } else if (mType <= DAT_00917570.FUN_0040dd91() + kTypeLastKind) {
                    EEUnitSet *set = DAT_00917570.FUN_0040dd73(mType - kTypeFirstSet);
                    result = set != NULL ? set->FUN_0052bfa4(unitClass) : result;
                }
            } else {
                result = false;
            }
        }
    }
    return result;
}

bool EESMObject::FUN_005b599a(EEUnit *unit, U32 distance, bool isOther)
{
    bool result = false;
    S32 x = unit->mTileX;
    S32 y = unit->mTileY;

    if (x != -10000) {
        FUN_005b5cae(false);
        S32 count = mUnits.size();
        for (S32 i = 0; i < count && !result; i++) {
            EEUnit *other = EEWorld::DAT_00918300.GetUnit(mUnits[i]);
            if (other != NULL && other != unit && other->mTileX != -10000) {
                S32 otherX, otherY;
                unit->FUN_0061680d(other, &otherX, &otherY);
                other->FUN_0061680d(unit, &x, &y);
                KEPT square = (otherX - x) * (otherX - x) + (otherY - y) * (otherY - y);
                switch (distance) {
                case 0: {
                    KEPT range = isOther ? unit->mUpgrade->GetLineOfSight() : other->mUpgrade->GetLineOfSight();
                    result = square <= range * range;
                    break;
                }
                case 1:
                    if (isOther) {
                        if (unit->mComplexUnit != NULL)
                            result = unit->mComplexUnit->FUN_005f0ce8(other);
                        else
                            result = false;
                    } else {
                        if (other->mComplexUnit != NULL)
                            result = other->mComplexUnit->FUN_005f0ce8(unit);
                        else
                            result = false;
                    }
                    break;
                case 2:
                    result = square <= 2.0f;
                    break;
                }
            }
        }
    }
    return result;
}

bool EESMObject::FUN_005b5af3(S32 x, S32 y, U32 distance, bool findsAnew)
{
    S32 otherX = 0;
    S32 otherY = 0;
    S32 count = mUnits.size();

    if (findsAnew)
        FUN_005b5cae(false);
    bool result = false;
    for (S32 i = 0; i < count && !result; i++) {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnits[i]);
        if (unit != NULL) {
            KEPT square = FUN_006310b7(unit, x, y, &otherX, &otherY);
            switch (distance) {
            case 0: {
                KEPT range = unit->mUpgrade->GetLineOfSight();
                result = square <= range * range;
                break;
            }
            case 1:
                if (unit->mComplexUnit != NULL)
                    result = unit->mComplexUnit->FUN_005f0e42(x, y);
                else
                    result = false;
                break;
            case 2:
                result = square <= 2.0f;
                break;
            }
        }
    }
    return result;
}

void EESMObject::FUN_005b5bdc(const EESMObject *other)
{
    mName = other->mName;
    mUnknown80 = other->mUnknown80;
    if (mUnknown80)
        mUnits = other->mUnits;
    mPlayers = other->mPlayers;
    mType = other->mType;
    mDbObject = other->mDbObject;
    mCountFrom = other->mCountFrom;
    mCountTo = other->mCountTo;
    mUnknown81 = other->mUnknown81;
    mInArea = other->mInArea;
    mIsNear = other->mIsNear;
    mInRange = other->mInRange;
    mUnknown74 = other->mUnknown74;
    mUnknown78 = other->mUnknown78;
    mUnknown7c = other->mUnknown7c;
    mArea = other->mArea;
    mDistance = other->mDistance;
    mNearObject = other->mNearObject;
    mAmongObject = other->mAmongObject;
    mProperty = other->mProperty;
    mRangeFrom = other->mRangeFrom;
    mRangeTo = other->mRangeTo;
    mUnknown58 = other->mUnknown58;
    mUnknown5c = other->mUnknown5c;
    mUnknown60 = other->mUnknown60;
    mID = other->mID;
    mInPercent = other->mInPercent;
}

bool EESMObject::FUN_005b5cae(bool evenIfDead)
{
    std::vector<U32> players;
    EESMObject *among = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mAmongObject);
    EESMObject *near_ = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mNearObject);
    EESMArea *area = EEWorld::DAT_00918300.mScenarioManager->FUN_0056dfb7(mArea);
    bool isNew = false;
    bool result;
    U32 i;

    // those that are dying are found when asked for by a state in which they are
    bool withDead = evenIfDead || mUnknown5c == 6001 || mUnknown5c == 6002 || mUnknown5c == 6003 || mUnknown5c == 6004;
    if (!mUnknown80) {
        if (mUnknown81 == true)
            mUnits.clear();
        if (mUnits.size() == 0) {
            isNew = true;
            if (mAmongObject != 0) {
                among->FUN_005b5cae(withDead);
                among->FUN_005b7b02(mUnits);
                EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, false);
                for (i = 0; i < mUnits.size(); i++) {
                    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnits[i]);
                    if (unit == NULL || !FUN_005b58a3(unit->GetClass()->GetIndex())
                        || std::find(players.begin(), players.end(), unit->GetPlayer()->GetPlayerNumber()) == players.end()) {
                        mUnits.erase(mUnits.begin() + i);
                        i--;
                    }
                }
            } else {
                EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, false);
                for (i = 0; i < players.size(); i++) {
                    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
                    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                        if (FUN_005b58a3(unit->GetClass()->GetIndex()))
                            mUnits.push_back(unit->GetUnitID());
                    }
                }
            }
            if (mUnits.size() < mCountFrom)
                mUnits.clear();
        }
    }

    result = false;
    for (S32 j = 0; j < (S32)mUnits.size(); j++) {
        bool isMeant = false;
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnits[j]);
        if (unit != NULL && (withDead || unit->mHitPoints > 0 || unit->GetClass()->mUnknown619)
            && (unit->GetComplexUnit() == NULL || unit->GetComplexUnit()->mUnknown1cc == NULL)) {
            isMeant = true;
            if (mUnknown78 != 0) {
                if (unit->GetComplexUnit() == NULL)
                    isMeant = false;
                else if (mUnknown78 == 1)
                    isMeant = isMeant && unit->GetComplexUnit()->GetState() == mUnknown5c;
                else
                    isMeant = isMeant && unit->GetComplexUnit()->GetState() != mUnknown5c;
            }
            if (isMeant && mInRange != 0) {
                S32 value = FUN_005b6fa0(mProperty, mInPercent, unit, 0, 0);
                if (mInRange == 1)
                    isMeant = isMeant && value >= (S32)mRangeFrom && value <= (S32)mRangeTo;
                else
                    isMeant = isMeant && (value < (S32)mRangeFrom || value > (S32)mRangeTo);
            }
            if (mUnknown7c != 0) {
                EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mUnknown60, &players, false);
                for (i = 0; i < players.size(); i++) {
                    if (mUnknown7c == 1)
                        isMeant = isMeant
                            && (EEWorld::DAT_00918300.GetPlayer(players[i])->mSelection->FUN_005f6507(unit->GetComplexUnit())
                                || EEWorld::DAT_00918300.GetPlayer(players[i])->mUnknown9d8 == unit);
                    else
                        isMeant = isMeant
                            && !EEWorld::DAT_00918300.GetPlayer(players[i])->mSelection->FUN_005f6507(unit->GetComplexUnit())
                            && EEWorld::DAT_00918300.GetPlayer(players[i])->mUnknown9d8 != unit;
                }
            }
            if (isMeant && mUnknown74 != 0) {
#ifdef PORT
                // the original asks those that it's to be selected by
                EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mUnknown58, &players, false);
#else
                EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mUnknown60, &players, false);
#endif
                for (U32 k = 0; k < players.size(); k++) {
                    if (mUnknown74 == 1)
                        isMeant = isMeant && FUN_00631b64(unit, EEWorld::DAT_00918300.GetPlayer(players[k]), false);
                    else
                        isMeant = isMeant && !FUN_00631b64(unit, EEWorld::DAT_00918300.GetPlayer(players[k]), false);
                }
            }
            if (isMeant && mInArea != 0) {
                if (mInArea == 1)
                    isMeant = isMeant && area != NULL && area->FUN_005a9e1d(unit);
                else
                    isMeant = isMeant && area != NULL && !area->FUN_005a9e1d(unit);
            }
            if (isMeant && mIsNear != 0) {
                if (mIsNear == 1)
                    isMeant = isMeant && near_ != NULL && near_->FUN_005b599a(unit, mDistance, false);
                else
                    isMeant = isMeant && near_ != NULL && !near_->FUN_005b599a(unit, mDistance, false);
            }
        }
        if (!isMeant && isNew == true) {
            mUnits.erase(mUnits.begin() + j);
            j--;
        }
        if (result || isMeant) {
            result = true;
            if (!isNew)
                break;
        } else {
            result = false;
        }
    }

    if (isNew == true) {
        if (mUnits.size() < mCountFrom) {
            mUnits.clear();
        } else {
            FUN_00440311(mUnits.begin(), mUnits.end());
            if (mUnits.size() > mCountTo)
                mUnits.erase(mUnits.begin() + mCountTo, mUnits.end());
        }
        result = mUnits.size() > 0;
        if (result && !mUnknown81)
            mUnknown80 = true;
    }
    SPEND(4, players.size());
    return result;
}

S32 EESMObject::FUN_005b636a()
{
    std::vector<S32> classes;
    std::vector<U32> units;
    EESMObject *among = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mAmongObject);
    S32 result = -1;

    if (among != NULL && mAmongObject != 0) {
        if (among->GetUnknown80()) {
            among->FUN_005b7b02(units);
            if (units.size() > 0) {
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units[0]);
                if (unit != NULL)
                    result = unit->GetClass()->GetIndex();
            }
        } else {
            result = among->FUN_005b636a();
        }
    } else if (GetDbObject() != 0) {
        result = GetDbObject();
    } else {
        for (S32 i = 0; i < (S32)kUnitClassCount; i++) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];
            if (unitClass != NULL && unitClass->GetClassType() != 9 && unitClass->GetClassType() != 11
                && unitClass->GetClassType() != 12 && unitClass->GetClassType() != 20) {
                if (mType == 0) {
                    classes.push_back(unitClass->GetIndex());
                } else if (mType <= kTypeLastEpoch) {
                    if (mType == unitClass->GetEpoch() + 1)
                        classes.push_back(unitClass->GetIndex());
                } else if (mType <= kTypeLastFamily) {
                    if (mType - kTypeFirstFamily == unitClass->GetFamily())
                        classes.push_back(unitClass->GetIndex());
                } else if (mType <= kTypeLastKind) {
                    if (mType - kTypeFirstKind == unitClass->GetField_224())
                        classes.push_back(unitClass->GetIndex());
                } else if (mType <= DAT_00917570.FUN_0040dd91() + kTypeLastKind) {
                    EEUnitSet *set = DAT_00917570.FUN_0040dd73(mType - kTypeFirstSet);
                    if (set != NULL && set->FUN_0052bfa4(unitClass->GetIndex()))
                        classes.push_back(unitClass->GetIndex());
                }
            }
        }
        if (classes.size() > 0)
            result = classes[gPhysicsThread->FUN_005531c2(0, classes.size() - 1)];
    }
    return result;
}

bool EESMObject::FUN_005b65a5(U32 unitClass, GE2DPoint &place, bool triesOutside)
{
    std::vector<U2DPoint<S32> > tiles;          // where it may be
    std::vector<U2DPoint<S32> > areaTiles;
    std::vector<U2DPoint<S32> > nearTiles;
    std::vector<U2DPoint<S32> > unitTiles;      // near one of the units
    std::vector<U2DPoint<S32> > cornerTiles;
    EESMObject *near_ = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mNearObject);
    EESMArea *area = EEWorld::DAT_00918300.mScenarioManager->FUN_0056dfb7(mArea);
    U32 width = EEWorld::DAT_00918300.GetMap()->mPlayableWidth;
    U32 height = EEWorld::DAT_00918300.GetMap()->mPlayableHeight;
    bool isFound = false;
    bool isPossible = false;
    bool hasTriedOutside = false;
    U32 i;

    if ((triesOutside && mInArea == 2 && area != NULL) || (mIsNear == 2 && near_ != NULL)) {
        hasTriedOutside = true;
        if (mIsNear == 2 && near_ != NULL)
            near_->FUN_005b5cae(false);
        for (i = 0; i < 25; i++) {
            S32 across = gPhysicsThread->FUN_005531c2(0, width - 1);
            S32 along = gPhysicsThread->FUN_005531c2(0, height - 1);
            S32 x = along + across;
            S32 y = along + (height - across);
            isPossible = true;
            if (mInArea == 2 && area != NULL) {
                GE2DPoint point((KEPT)x, (KEPT)y);
                if (area->FUN_005a9ea0(U2DPoint<S32>((S32)point.GetX(), (S32)point.GetY())))
                    isPossible = false;
            }
            if (mIsNear == 2 && near_ != NULL && near_->FUN_005b5af3(x, y, mDistance, false))
                isPossible = false;
            if (isPossible)
                tiles.push_back(U2DPoint<S32>(x, y));
        }
    } else {
        if (mInArea == 1 && area != NULL) {
            if (area->FUN_005aa1aa()) {
                isPossible = true;
                place.SetX(DAT_0082c730);
                isFound = true;
                place.SetY(DAT_0082c730);
            } else if (area->FUN_005aa1bf()) {
                isFound = false;
            } else {
                area->FUN_005aa1e1(areaTiles);
            }
        } else if (mInArea == 2 && area != NULL) {
#ifdef PORT
            // the original's comparisons never keep a tile out
            for (U32 across = 0; across < width; across++) {
                for (U32 along = 0; along < height; along++) {
                    for (S32 more = 0; more < 2; more++) {
                        U2DPoint<S32> tile(across + along + more, across + height - along);

                        if (area->FUN_005aa1aa() || !area->FUN_005a9ea0(tile))
                            areaTiles.push_back(tile);
                    }
                }
            }
#else
            if (!area->FUN_005aa1aa() && area->mUnknown5c != 0)
                area->FUN_005aa1e1(areaTiles);
            for (U32 across = 0; across < width; across++) {
                for (U32 along = 0; along < height; along++) {
                    S32 x = across + along;
                    S32 y = across + height - along;
                    // it looks for them among the wrong ones, which are none yet (docs/BUGS.md)
                    if (!area->FUN_005aa1aa()) {
                        if (area->mUnknown5c == 0) {
                            if (IS_OUTSIDE(area->mRectangle, x, y))
                                areaTiles.push_back(U2DPoint<S32>(x, y));
                        } else {
                            if (std::find(unitTiles.begin(), unitTiles.end(), U2DPoint<S32>(x, y)) == unitTiles.end())
                                areaTiles.push_back(U2DPoint<S32>(x, y));
                        }
                    } else {
                        areaTiles.push_back(U2DPoint<S32>(x, y));
                    }
                    x++;
                    if (!area->FUN_005aa1aa()) {
                        if (area->mUnknown5c == 0) {
                            if (IS_OUTSIDE(area->mRectangle, x, y))
                                areaTiles.push_back(U2DPoint<S32>(x, y));
                        } else {
                            if (std::find(unitTiles.begin(), unitTiles.end(), U2DPoint<S32>(x, y)) == unitTiles.end())
                                areaTiles.push_back(U2DPoint<S32>(x, y));
                        }
                    } else {
                        areaTiles.push_back(U2DPoint<S32>(x, y));
                    }
                }
            }
#endif
        }
        if (mIsNear != 0 && near_ != NULL
            && ((near_->mUnknown7c != 0 && near_->mUnits.size() != 0) || near_->FUN_005b5cae(false))) {
            for (i = 0; i < near_->mUnits.size(); i++) {
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(near_->mUnits[i]);
                if (unit != NULL && unit->mHitPoints > 0) {
                    unitTiles.clear();
                    cornerTiles.clear();
                    switch (mDistance) {
                    case 0:
                        if (unit->mUpgrade->GetLineOfSight() > 0.0f)
                            FUN_00635288(GE3DPoint((KEPT)unit->mTileX, (KEPT)unit->mTileY, 0.0f),
                                         unit->mUpgrade->GetLineOfSight(), unitTiles);
                        break;
                    case 1:
                        if (unit->mUpgrade->GetRange() > 0.0f)
                            FUN_00635288(GE3DPoint((KEPT)unit->mTileX, (KEPT)unit->mTileY, 0.0f),
                                         unit->mUpgrade->GetRange(), unitTiles);
                        break;
                    case 2:
                        FUN_00630c3b(unit->mTileX, unit->mTileY, unit->GetClass()->mField_194, unitTiles);
                        FUN_00631425(false, unit->mTileX, unit->mTileY, unit->GetClass()->mField_194, cornerTiles);
                        break;
                    }
                }
                U32 j;
                for (j = 0; j < unitTiles.size(); j++)
                    nearTiles.push_back(unitTiles[j]);
                for (j = 0; j < cornerTiles.size(); j++)
                    nearTiles.push_back(cornerTiles[j]);
            }
            if (mIsNear == 2) {
                unitTiles = nearTiles;
                nearTiles.clear();
                for (U32 across = 0; across < width; across++) {
                    for (U32 along = 0; along < height; along++) {
                        S32 x = across + along;
                        S32 y = across + height - along;
                        if (std::find(unitTiles.begin(), unitTiles.end(), U2DPoint<S32>(x, y)) == unitTiles.end())
                            nearTiles.push_back(U2DPoint<S32>(x, y));
                    }
                }
            }
        }
        if (mInArea != 0) {
            if (mIsNear != 0) {
                for (i = 0; i < areaTiles.size(); i++) {
                    if (std::find(nearTiles.begin(), nearTiles.end(), areaTiles[i]) != nearTiles.end())
                        tiles.push_back(areaTiles[i]);
                }
            } else {
                tiles = areaTiles;
            }
        } else if (mIsNear != 0) {
            tiles = nearTiles;
        }
    }
    if (!isPossible || hasTriedOutside) {
        S32 size = EEUnitClass::DAT_009418a0[unitClass]->mField_194;
        std::vector<U2DPoint<S32> >::iterator it;
        FUN_0042f21c(tiles.begin(), tiles.end());
        for (it = tiles.begin(); !isFound && it != tiles.end(); ++it) {
            S32 x = (*it).GetX();
            S32 y = (*it).GetY();
            if (FUN_0062e940(NULL, unitClass, x, y, size, size, false)) {
                if (size == 1) {
                    isFound = true;
                    place.SetX((KEPT)x);
                    place.SetY((KEPT)y);
                } else {
                    // its other corner has to be allowed, too
                    for (i = 0; i < tiles.size(); i++) {
                        if (tiles[i].GetX() == x + size - 1 && tiles[i].GetY() == y + size - 1) {
                            isFound = true;
                            place.SetX((KEPT)x);
                            place.SetY((KEPT)y);
                            break;
                        }
                    }
                    if ((isFound && unitClass == 0x24) || unitClass == 0x41) {
                        // these two need land at one of their sides
                        isFound = false;
                        for (S32 nextX = x - 1; nextX <= x + size && !isFound; nextX++) {
                            for (S32 nextY = y - 1; !isFound && nextY <= y + size; nextY++) {
                                RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(nextX, nextY);
                                if (tile != NULL && !tile->GetIsFlat())
                                    isFound = true;
                            }
                        }
                    }
                }
            }
        }
    }
    if (!isFound && triesOutside && hasTriedOutside)
        isFound = FUN_005b65a5(unitClass, place, false);
    return isFound;
}

S32 EESMObject::FUN_005b6fa0(U32 property, bool isInPercent, EEUnit *unit, S32, S32)
{
    S32 result = 0;

    if (unit != NULL) {
        EEComplexUnit *complexUnit = unit->mComplexUnit;
        EEUnitClass *unitClass = unit->mClass;
        EEUnitClassUpgrade *upgrade = unit->mUpgrade;
        switch (property) {
        case 0:
            result = unit->mHitPoints;
            if (isInPercent && upgrade != NULL)
                SET_PERCENT(result, upgrade->GetHitPoints());
            break;
        case 2:
            if (unit->mResource != kStone)
                break;
            goto amount;
        case 3:
            if (unit->mResource != kGold)
                break;
            goto amount;
        case 4:
            if (unit->mResource != kWood)
                break;
            goto amount;
        case 5:
            if (unit->mResource != kFood)
                break;
            goto amount;
        case 6:
            if (unit->mResource != kIron)
                break;
            // falls through
        case 1:
        amount:
            result = unit->mResourceAmount;
            if (isInPercent && upgrade != NULL)
                SET_PERCENT(result, upgrade->GetCarryAmount());
            break;
        case 7:
            if (complexUnit != NULL) {
                result = complexUnit->mFlightTime * 0.001f;
                if (isInPercent && upgrade != NULL)
                    SET_PERCENT(result, upgrade->GetFlightTime());
            }
            break;
        case 8:
            if (complexUnit != NULL) {
                result = complexUnit->FUN_0042e347();
                if (isInPercent && upgrade != NULL)
                    SET_PERCENT(result, upgrade->mMaxObjectsCarried);
            }
            break;
        case 9:
            if (complexUnit != NULL) {
                result = complexUnit->mUnknown284;
                if (isInPercent && unitClass != NULL)
                    SET_PERCENT(result, unitClass->mField_338);
            }
            break;
        case 10:
            if (complexUnit != NULL) {
                result = complexUnit->mAmmunition;
                if (isInPercent && unitClass != NULL)
                    SET_PERCENT(result, (U32)unitClass->mAmmunition);
            }
            break;
        case 11:
            if (complexUnit != NULL)
                result = complexUnit->mUnknown337;
            break;
        case 12:
            if (complexUnit != NULL) {
                result = complexUnit->mReloadTime;
                if (isInPercent && upgrade != NULL)
                    SET_PERCENT(result, upgrade->GetReloadTime());
            }
            break;
        case 13:
            if (complexUnit != NULL) {
                result = complexUnit->mModel.GetScale();
                if (isInPercent && upgrade != NULL)
                    SET_PERCENT(result, upgrade->GetField_e8());
            } else {
                result = upgrade != NULL ? URound(upgrade->GetField_e8()) : 1;
            }
            break;
        case 14:
            if (complexUnit != NULL) {
                result = complexUnit->mPower;
                if (isInPercent && upgrade != NULL)
                    SET_PERCENT(result, upgrade->GetPower());
            }
#ifdef PORT
            break;
#endif
            // falls through (docs/BUGS.md)
        case 15:
            if (complexUnit != NULL) {
                result = complexUnit->mRottingAwayTime;
                if (isInPercent && unitClass != NULL)
                    SET_PERCENT(result, unitClass->mField_1a8);
            }
            break;
        case 16:
            if (complexUnit != NULL)
                result = complexUnit->mUnknown340;
            break;
        case 17:
            result = complexUnit != NULL ? complexUnit->GetUnknowncc(0) : result;
            break;
        case 18:
            if (complexUnit != NULL)
                result = complexUnit->GetUnknowncc(1);
            break;
        case 19:
            if (complexUnit != NULL)
                result = complexUnit->GetUnknowncc(2);
            break;
        case 20:
            result = upgrade->mArmor[0] - upgrade->GetUnitClass()->mArmor[0];
            if (isInPercent) {
                if (unitClass->mArmor[0] > 0)
                    result = result * 100.0f / unitClass->mArmor[0];
                else
                    result = 100;
            }
            break;
        case 22:
#ifdef PORT
            result = upgrade->mArmor[2] - upgrade->GetUnitClass()->mArmor[2];
            if (isInPercent)
                result = unitClass->mArmor[2] > 0 ? (S32)(result * 100.0f / unitClass->mArmor[2]) : 100;
            break;
#endif
        case 21:
            result = upgrade->mArmor[1] - upgrade->GetUnitClass()->mArmor[1];
            if (isInPercent) {
                if (unitClass->mArmor[1] > 0)
                    result = result * 100.0f / unitClass->mArmor[1];
                else
                    result = 100;
            }
            break;
        case 23:
            result = upgrade->mArmor[3] - upgrade->GetUnitClass()->mArmor[3];
            if (isInPercent) {
                if (unitClass->mArmor[3] > 0)
                    result = result * 100.0f / unitClass->mArmor[3];
                else
                    result = 100;
            }
            break;
        case 24:
            result = upgrade->mArmor[4] - upgrade->GetUnitClass()->mArmor[4];
            if (isInPercent) {
                if (unitClass->mArmor[4] > 0)
                    result = result * 100.0f / unitClass->mArmor[4];
                else
                    result = 100;
            }
            break;
        case 25:
            result = upgrade->mArmor[5] - upgrade->GetUnitClass()->mArmor[5];
            if (isInPercent) {
                if (unitClass->mArmor[5] > 0)
                    result = result * 100.0f / unitClass->mArmor[5];
                else
                    result = 100;
            }
            break;
        case 26:
            result = upgrade->mReloadTime - upgrade->GetUnitClass()->GetReloadTime();
            if (isInPercent) {
                if (unitClass->GetReloadTime() > 0)
                    result = result * 100.0f / unitClass->GetReloadTime();
                else
                    result = 100;
            }
            break;
        case 27:
            result = upgrade->mAttack - upgrade->GetUnitClass()->GetAttack();
            if (isInPercent) {
                if (unitClass->GetAttack() > 0)
                    result = result * 100.0f / unitClass->GetAttack();
                else
                    result = 100;
            }
            break;
        case 28:
            result = upgrade->mWorkRate - upgrade->GetUnitClass()->mWorkRate;
            if (isInPercent) {
                if (unitClass->mWorkRate > 0)
                    result = result * 100.0f / unitClass->mWorkRate;
                else
                    result = 100;
            }
            break;
        case 29:
            result = (upgrade->mFlightTime - upgrade->GetUnitClass()->GetFlightTime()) * 0.001f;
            if (isInPercent) {
                if (unitClass->GetFlightTime() > 0)
                    result = result * 100.0f / (unitClass->GetFlightTime() * 0.001f);
                else
                    result = 100;
            }
            break;
        case 30:
            result = upgrade->mLeadership - upgrade->GetUnitClass()->GetLeadership();
            if (isInPercent) {
                if (unitClass->GetLeadership() > 0)
                    result = result * 100.0f / unitClass->GetLeadership();
                else
                    result = 100;
            }
            break;
        case 31:
            result = upgrade->mMaxObjectsCarried - upgrade->GetUnitClass()->mMaxObjectsCarried;
            if (isInPercent) {
                if (unitClass->mMaxObjectsCarried > 0)
                    result = result * 100.0f / unitClass->mMaxObjectsCarried;
                else
                    result = 100;
            }
            break;
        case 32:
            result = upgrade->mRepairRate - upgrade->GetUnitClass()->mRepairRate;
            if (isInPercent) {
                if (unitClass->mRepairRate > 0)
                    result = result * 100.0f / unitClass->mRepairRate;
                else
                    result = 100;
            }
            break;
        case 33:
            result = upgrade->mHitPoints - upgrade->GetUnitClass()->GetHitPoints();
            if (isInPercent) {
                if (unitClass->GetHitPoints() > 0)
                    result = result * 100.0f / unitClass->GetHitPoints();
                else
                    result = 100;
            }
            break;
        case 34:
            result = upgrade->mCarryAmount - upgrade->GetUnitClass()->mCarryAmount;
            if (isInPercent) {
                if (unitClass->mCarryAmount > 0)
                    result = result * 100.0f / unitClass->mCarryAmount;
                else
                    result = 100;
            }
            break;
        case 35:
            result = upgrade->mHealingPoints - upgrade->GetUnitClass()->mHealingPoints;
            if (isInPercent) {
                if (unitClass->mHealingPoints > 0)
                    result = result * 100.0f / unitClass->mHealingPoints;
                else
                    result = 100;
            }
            break;
        case 36:
            result = upgrade->mRange - upgrade->GetUnitClass()->GetRange();
            if (isInPercent) {
                if (unitClass->GetRange() > 0.0f)
                    result = result * 100.0f / unitClass->GetRange();
                else
                    result = 100;
            }
            break;
        case 37:
            result = upgrade->mLineOfSight - upgrade->GetUnitClass()->GetLineOfSight();
            if (isInPercent) {
                if (unitClass->GetLineOfSight() > 0.0f)
                    result = result * 100.0f / unitClass->GetLineOfSight();
                else
                    result = 100;
            }
            break;
        case 38:
            result = (upgrade->mSpeed - upgrade->GetUnitClass()->GetSpeed()) * 20.0f;
            if (isInPercent) {
                if (unitClass->GetSpeed() > 0.0001f)
                    result = result * 100.0f / (unitClass->GetSpeed() * 20.0f);
                else
                    result = 100;
            }
            break;
        case 39:
            result = upgrade->mPower - upgrade->GetUnitClass()->mPower;
            if (isInPercent) {
                if (unitClass->mPower > 0)
                    result = result * 100.0f / unitClass->mPower;
                else
                    result = 100;
            }
            break;
        case 40:
            result = upgrade->mUnknown160;
            break;
        case 41:
            result = upgrade->mUnknownf8 * 100.0f;
            break;
        case 42:
            result = upgrade->GetArmor(0);
            if (isInPercent) {
                if (unitClass->mArmor[0] > 0)
                    result = result * 100.0f / unitClass->mArmor[0];
                else
                    result = 100;
            }
            break;
        case 44:
#ifdef PORT
            result = upgrade->GetArmor(2);
            if (isInPercent)
                result = unitClass->mArmor[2] > 0 ? (S32)(result * 100.0f / unitClass->mArmor[2]) : 100;
            break;
#endif
        case 43:
            result = upgrade->GetArmor(1);
            if (isInPercent) {
                if (unitClass->mArmor[1] > 0)
                    result = result * 100.0f / unitClass->mArmor[1];
                else
                    result = 100;
            }
            break;
        case 45:
            result = upgrade->GetArmor(3);
            if (isInPercent) {
                if (unitClass->mArmor[3] > 0)
                    result = result * 100.0f / unitClass->mArmor[3];
                else
                    result = 100;
            }
            break;
        case 46:
            result = upgrade->GetArmor(4);
            if (isInPercent) {
                if (unitClass->mArmor[4] > 0)
                    result = result * 100.0f / unitClass->mArmor[4];
                else
                    result = 100;
            }
            break;
        case 47:
            result = upgrade->GetArmor(5);
            if (isInPercent) {
                if (unitClass->mArmor[5] > 0)
                    result = result * 100.0f / unitClass->mArmor[5];
                else
                    result = 100;
            }
            break;
        case 48:
            result = upgrade->GetReloadTime();
            if (isInPercent) {
                if (unitClass->GetReloadTime() > 0)
                    result = result * 100.0f / unitClass->GetReloadTime();
                else
                    result = 100;
            }
            break;
        case 49:
            result = upgrade->GetAttack();
            if (isInPercent) {
                if (unitClass->GetAttack() > 0)
                    result = result * 100.0f / unitClass->GetAttack();
                else
                    result = 100;
            }
            break;
        case 50:
            result = upgrade->mWorkRate;
            if (isInPercent) {
                if (unitClass->mWorkRate > 0)
                    result = result * 100.0f / unitClass->mWorkRate;
                else
                    result = 100;
            }
            break;
        case 51:
            result = upgrade->GetFlightTime() * 0.001f;
            if (isInPercent) {
                if (unitClass->GetFlightTime() > 0)
                    result = result * 100.0f / (unitClass->GetFlightTime() * 0.001f);
                else
                    result = 100;
            }
            break;
        case 52:
            result = upgrade->GetLeadership();
            if (isInPercent) {
                if (unitClass->GetLeadership() > 0)
                    result = result * 100.0f / unitClass->GetLeadership();
                else
                    result = 100;
            }
            break;
        case 53:
            result = upgrade->mMaxObjectsCarried;
            if (result == 0) {
                result = unitClass->mField_338;
                if (isInPercent)
                    result = 100;
            } else {
                if (isInPercent) {
                    if (unitClass->mMaxObjectsCarried > 0)
                        result = result * 100.0f / unitClass->mMaxObjectsCarried;
                    else
                        result = 100;
                }
            }
            break;
        case 54:
            result = upgrade->GetRepairRate();
            if (isInPercent) {
                if (unitClass->mRepairRate > 0)
                    result = result * 100.0f / unitClass->mRepairRate;
                else
                    result = 100;
            }
            break;
        case 55:
            result = upgrade->GetHitPoints();
            if (isInPercent) {
                if (unitClass->GetHitPoints() > 0)
                    result = result * 100.0f / unitClass->GetHitPoints();
                else
                    result = 100;
            }
            break;
        case 56:
            result = upgrade->GetCarryAmount();
            if (isInPercent) {
                if (unitClass->mCarryAmount > 0)
                    result = result * 100.0f / unitClass->mCarryAmount;
                else
                    result = 100;
            }
            break;
        case 57:
            result = upgrade->mHealingPoints;
            if (isInPercent) {
                if (unitClass->mHealingPoints > 0)
                    result = result * 100.0f / unitClass->mHealingPoints;
                else
                    result = 100;
            }
            break;
        case 58:
            result = upgrade->GetRange();
            if (isInPercent) {
                if (unitClass->GetRange() > 0.0f)
                    result = result * 100.0f / unitClass->GetRange();
                else
                    result = 100;
            }
            break;
        case 59:
            result = upgrade->GetLineOfSight();
            if (isInPercent) {
                if (unitClass->GetLineOfSight() > 0.0f)
                    result = result * 100.0f / unitClass->GetLineOfSight();
                else
                    result = 100;
            }
            break;
        case 60:
            result = upgrade->GetSpeed() * 20.0f;
            if (isInPercent) {
                if (unitClass->GetSpeed() > 0.0001f)
                    result = result * 100.0f / (unitClass->GetSpeed() * 20.0f);
                else
                    result = 100;
            }
            break;
        case 61:
            result = upgrade->GetPower();
            if (isInPercent) {
                if (unitClass->mPower > 0.0f)
                    result = result * 100.0f / unitClass->mPower;
                else
                    result = 100;
            }
            break;
        case 62:
        case 63:
            result = 0;
            break;
        case 64:
            result = unitClass->mField_1b0;
            if (isInPercent)
                result = 100;
            break;
        case 65:
            result = unitClass->mField_1ac;
            if (isInPercent)
                result = 100;
            break;
        case 66:
            result = unitClass->GetField_194();
            if (isInPercent)
                result = 100;
            break;
        case 67:
            result = unitClass->GetField_1d4();
            if (isInPercent)
                result = 100;
            break;
        case 68:
            result = unitClass->mMinRange;
            if (isInPercent)
                result = 100;
            break;
        case 69:
            result = unitClass->mField_1e9 ? 1 : 0;
            if (isInPercent)
                result = 100;
            break;
        case 70:
            result = unitClass->mField_1e8 ? 1 : 0;
            if (isInPercent)
                result = 100;
            break;
        case 71:
            result = unitClass->mField_1ea ? 1 : 0;
            if (isInPercent)
                result = 100;
            break;
        case 72:
            result = unitClass->mField_2e3 ? 1 : 0;
            if (isInPercent)
                result = 100;
            break;
        case 73:
        case 74:
            result = 0;
            if (isInPercent)
                result = 100;
            break;
        }
    }
    return result;
}

void EESMObject::FUN_005b7b02(std::vector<U32> &units)
{
    units = mUnits;
}

S32 EESMObject::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count = 0;
    U32 unit = 0;

    result = mName.Load(*file);
    if (result == keseOK)
        result = file->Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            result = file->Read(unit);
            if (result != keseOK)
                return result;
            mUnits.push_back(unit);
        }
    }
    if (result == keseOK)
        result = file->Read(mUnknown80);
    if (result == keseOK)
        result = file->Read(mPlayers);
    if (result == keseOK)
        result = file->Read(mType);
    if (result == keseOK)
        result = file->Read(mDbObject);
    if (result == keseOK)
        result = file->Read(mAmongObject);
    if (result == keseOK)
        result = file->Read(mCountFrom);
    if (result == keseOK)
        result = file->Read(mCountTo);
    if (result == keseOK)
        result = file->Read(mUnknown81);
    if (result == keseOK)
        result = file->Read(mInArea);
    if (result == keseOK)
        result = file->Read(mIsNear);
    if (result == keseOK)
        result = file->Read(mInRange);
    if (result == keseOK)
        result = file->Read(mUnknown74);
    if (result == keseOK)
        result = file->Read(mUnknown78);
    if (result == keseOK)
        result = file->Read(mUnknown7c);
    if (result == keseOK)
        result = file->Read(mArea);
    if (result == keseOK)
        result = file->Read(mDistance);
    if (result == keseOK)
        result = file->Read(mNearObject);
    if (result == keseOK)
        result = file->Read(mProperty);
    // three properties came into the middle
    if (result == keseOK && major <= 0 && minor < 205) {
        if (mProperty > 16)
            mProperty += 3;
    }
    if (result == keseOK)
        result = file->Read(mRangeFrom);
    if (result == keseOK)
        result = file->Read(mRangeTo);
    if (result == keseOK)
        result = file->Read(mUnknown58);
    if (result == keseOK)
        result = file->Read(mUnknown5c);
    if (result == keseOK)
        result = file->Read(mUnknown60);
    if (result != keseOK)
        return result;
    if (minor >= 21) {
        result = file->Read(mInPercent);
        if (result != keseOK)
            return result;
    }
    result = file->Read(mID);
    return result;
}

void EESMObject::FUN_005b7d69(U32 area, U32 other)
{
    if (mArea == area)
        mArea = other == -1 ? 0 : other;
    else if (mArea == other)
        mArea = area;
    else if (other == -1 && mArea > area)
        mArea--;
}

void EESMObject::FUN_005b7d9f(U32 object, U32 other)
{
    if (mAmongObject == object)
        mAmongObject = other == -1 ? 0 : other;
    else if (mAmongObject == other)
        mAmongObject = object;
    else if (other == -1 && mAmongObject > object)
        mAmongObject--;
    if (mNearObject == object)
        mNearObject = other == -1 ? 0 : other;
    else if (mNearObject == other)
        mNearObject = object;
    else if (other == -1 && mNearObject > object)
        mNearObject--;
}

void EESMObject::FUN_005b7dfc(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mArea, places);
}

void EESMObject::FUN_005b7e0e(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mAmongObject, places);
    FUN_005a9d1b(mNearObject, places);
}

void EESMObject::FUN_005b7e32(U32 unit, U32 other)
{
    S32 count = mUnits.size();

    for (S32 i = 0; i < count; i++) {
        if (mUnits[i] == unit)
            mUnits[i] = other;
    }
}

S32 EESMObject::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count;
    U32 unit;

    result = mName.Save(*file);
    count = mUnits.size();
    if (result == keseOK)
        result = file->Write(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            unit = GetUnit(i);
            result = file->Write(unit);
            if (result != keseOK)
                return result;
        }
    }
    if (result == keseOK)
        result = file->Write(mUnknown80);
    if (result == keseOK)
        result = file->Write(mPlayers);
    if (result == keseOK)
        result = file->Write(mType);
    if (result == keseOK)
        result = file->Write(mDbObject);
    if (result != keseOK)
        return result;
    if (minor >= 42) {
        result = file->Write(mAmongObject);
        if (result != keseOK)
            return result;
    }
    result = file->Write(mCountFrom);
    if (result == keseOK)
        result = file->Write(mCountTo);
    if (result == keseOK)
        result = file->Write(mUnknown81);
    if (result == keseOK)
        result = file->Write(mInArea);
    if (result == keseOK)
        result = file->Write(mIsNear);
    if (result == keseOK)
        result = file->Write(mInRange);
    if (result == keseOK)
        result = file->Write(mUnknown74);
    if (result == keseOK)
        result = file->Write(mUnknown78);
    if (result == keseOK)
        result = file->Write(mUnknown7c);
    if (result == keseOK)
        result = file->Write(mArea);
    if (result == keseOK)
        result = file->Write(mDistance);
    if (result == keseOK)
        result = file->Write(mNearObject);
    if (result == keseOK)
        result = file->Write(mProperty);
    if (result == keseOK)
        result = file->Write(mRangeFrom);
    if (result == keseOK)
        result = file->Write(mRangeTo);
    if (result == keseOK)
        result = file->Write(mUnknown58);
    if (result == keseOK)
        result = file->Write(mUnknown5c);
    if (result == keseOK)
        result = file->Write(mUnknown60);
    if (result != keseOK)
        return result;
    if (minor >= 21) {
        result = file->Write(mInPercent);
        if (result != keseOK)
            return result;
    }
    result = file->Write(mID);
    return result;
}

void EESMObject::FUN_005b8f23(const UWideString &name)
{
    UWideString exists = name + " Exists";

    mName = name;
    if (EEWorld::DAT_00918300.mScenarioManager != NULL) {
        U32 place = EEWorld::DAT_00918300.mScenarioManager->FUN_005a3094(this);
        std::vector<EESMCondition *> &conditions = EEWorld::DAT_00918300.mScenarioManager->mConditions;
        for (U32 i = 1; i < conditions.size(); i++) {
            EESMCondition *condition = conditions[i];
            if (condition->mKind == 1 && condition->mObject == place)
                condition->mName = exists;
        }
    }
}

void FUN_005b80ff(U32 property, bool isInPercent, EEPlayer *player, EEUnitClassUpgrade *upgrade, U32 number, U32 how)
{
    std::vector<EEUnit *> units;
    std::vector<EEHerd *> herds;
    EESMEffect change;
    EEUnit *unit;
    U32 i;
    S32 amount = number;
    S32 kind = 0;
    float speed = number;
    bool isAdded = how == 0;
    KEPT value;

    change.mKind = kEffectObject;
    change.mObjectAction = kChangesProperty;
    change.mUnknown154 = -1;
    change.mUnknown150 = upgrade != NULL ? upgrade->mUnitClass->GetIndex() : 0;
    change.mUnknown11c = player != NULL ? player->GetPlayerNumber() : -1;
    change.mObject = 0;
    change.mUnknown190 = false;
    change.mUnknown148 = property;
    change.mUnknown108 = how;
    if (upgrade != NULL) {
        switch (property) {
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25: {
            switch (property) {
            case 20:
                kind = 0;
                break;
            case 21:
                kind = 1;
                break;
            case 22:
                kind = 2;
                break;
            case 23:
                kind = 3;
                break;
            case 24:
                kind = 4;
                break;
            case 25:
                kind = 5;
                break;
            }
            CHANGE_NUMBER(upgrade->mUnitClass->mArmor[kind]);
#ifdef PORT
            value = upgrade->mArmor[kind] + value;
#else
            value = upgrade->mArmor[kind] - upgrade->mUnitClass->mArmor[kind] + value;
#endif
            if (value < 0.0f)
                value = 0.0f;
            upgrade->mArmor[kind] = value;
            break;
        }
        case 26:
            CHANGE_WHOLE(mReloadTime);
            break;
        case 27:
            CHANGE_NUMBER(upgrade->mUnitClass->mAttack);
            value = upgrade->GetAttack() + value;
            if (value < 0.0f)
                value = 0.0f;
            upgrade->mAttack = value;
            break;
        case 28:
            CHANGE_WHOLE(mWorkRate);
            break;
        case 29:
            if (isInPercent)
                amount = URound((KEPT)upgrade->mUnitClass->mFlightTime * (S32)number * 0.01f);
            change.mUnknown14c = amount;
            if (!isInPercent)
                amount = amount * (float)(1.0f / 0.001f) + 0.5f;
            if (!isAdded)
                amount = -amount;
            ADD_WHOLE(mFlightTime);
            break;
        case 30:
            CHANGE_NUMBER(upgrade->mUnitClass->mLeadership);
            value = upgrade->GetLeadership() + value;
            if (value < 0.0f)
                value = 0.0f;
            upgrade->mLeadership = value;
            break;
        case 31:
            CHANGE_WHOLE(mMaxObjectsCarried);
            break;
        case 32:
            CHANGE_WHOLE(mRepairRate);
            break;
        case 33:
            GET_CHANGE(mHitPoints);
            amount += upgrade->mHitPoints;
            if (amount < 0)
                amount = 0;
            if (amount <= 1)
                amount = 1;
            upgrade->mHitPoints = amount;
            break;
        case 34:
            CHANGE_WHOLE(mCarryAmount);
            break;
        case 35:
            CHANGE_WHOLE(mHealingPoints);
            break;
        case 36:
            CHANGE_NUMBER(upgrade->mUnitClass->GetRange());
            value = upgrade->GetRange() + value;
            if (value < 0.0f)
                value = 0.0f;
            upgrade->FUN_0062814d(value);
            break;
        case 37:
            CHANGE_NUMBER(upgrade->mUnitClass->GetLineOfSight());
            speed = upgrade->GetLineOfSight() + value;
            if (speed < 0.0f)
                speed = 0.0f;
            for (unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                if (unit->mComplexUnit != NULL && unit->mClass == upgrade->mUnitClass) {
                    unit->mComplexUnit->FUN_005f34b5();
                    units.push_back(unit);
                }
            }
            upgrade->mLineOfSight = speed;
            for (i = 0; i < units.size(); i++)
                units[i]->FUN_005f3467();
            break;
        case 38:
            if (isInPercent)
                speed = upgrade->mUnitClass->GetSpeed() * (S32)number * 0.01f;
            change.mUnknown14c = URound(speed);
            if (!isInPercent)
                value = (S32)number * 0.05f;
            else
                value = speed;
            if (!isAdded)
                value = -value;
            value = upgrade->GetSpeed() + value;
            if (value < kLeastSpeed)
                value = kLeastSpeed;
            upgrade->FUN_00628051(value);
            break;
        case 39:
            CHANGE_WHOLE(mPower);
            break;
        case 40: {
            if (isInPercent)
                amount = amount > 0;
            change.mUnknown14c = amount;
            if (!isAdded)
                amount = -amount;
            amount += upgrade->mUnknown160 ? 1 : 0;
            if (amount < 0)
                amount = 0;
            upgrade->mUnknown160 = amount > 0;
            player->FUN_00556ae2(herds, upgrade->mUnitClass->GetIndex());
            for (S32 j = herds.size() - 1; j >= 0; j--)
                herds[j]->mUnknownf9 = upgrade->mUnknown160;
            break;
        }
        case 41:
            change.mUnknown14c = amount;
            if (!isAdded)
                amount = -amount;
            amount += (S32)(upgrade->GetUnknownf8() * 100.0f);
            if (amount < 0)
                amount = 0;
            upgrade->mUnknownf8 = amount * 0.01f;
            break;
        }
        EEWorld::DAT_00918300.mScenarioManager->FUN_0059fe04(&change);
    }
}

void FUN_005b8823(U32 property, bool isInPercent, EEUnit *unit, S32 from, U32 to, bool isOutside, U32 how)
{
    std::vector<EEUnit *> units;                // for nothing
    std::vector<EEComplexUnit *> garrison;
    EESMEffect change;
    EEUnitClassUpgrade *upgrade = NULL;
    EEUnitClass *unitClass = NULL;
    EEComplexUnit *complexUnit = NULL;
    S32 value;

    if (unit != NULL) {
        unitClass = unit->mClass;
        upgrade = unit->mUpgrade;
        complexUnit = unit->mComplexUnit;
    }
    change.mKind = kEffectObject;
    change.mObjectAction = kChangesProperty;
    change.mUnknown154 = unit != NULL ? unit->GetUnitID() : -1;
    change.mUnknown150 = unitClass != NULL ? unitClass->GetIndex() : 0;
    change.mUnknown11c = unit != NULL ? unit->mPlayer->GetPlayerNumber() : -1;
    change.mUnknown190 = false;
    change.mUnknown148 = property;
    change.mObject = 0;
    change.mUnknown108 = how;
    if (to != 0)
        value = gPhysicsThread->FUN_005531c2(from, to);
    else
        value = from;
    if (isOutside) {
        if (!isInPercent) {
            value = gPhysicsThread->FUN_005531c2(0, from);
        } else {
            value = gPhysicsThread->FUN_005531c2(0, (to <= 100 ? 100 - to : 0) + from);
            if (value >= from)
                value += to - from + 1;
        }
    }
    change.mUnknown14c = value;
    switch (property) {
    case 0:
        if (unit != NULL && unit->mHitPoints > 0) {
            if (isInPercent)
                value = URound((KEPT)upgrade->mHitPoints * value * 0.01f);
            if (how == 0)
                value += unit->mHitPoints;
            else if (how == 1)
                value = unit->mHitPoints - value;
            if (value <= 0) {
                if (unit->mClass->mClassType == 1) {
                    unit->SetResourceAmount(0);
                    unit->GetPlayer()->FUN_0055c397(unit, false);
                    unit->GetPlayer()->FUN_0055fd76(unit, false);
                } else {
                    unit->FUN_00616c31(false, false, false);
                }
            } else {
                unit->FUN_00616f30(value);
            }
        }
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6: {
        U32 resource;
        if (isInPercent)
            value = URound((KEPT)upgrade->mCarryAmount * value * 0.01f);
        if (how == 0)
            value += unit->mResourceAmount;
        else if (how == 1)
            value = unit->mResourceAmount - value;
        if (value < 0)
            value = 0;
        switch (property) {
        case 1:
            if (complexUnit == NULL || complexUnit->GetState() != kStateGatherResource) {
                unit->SetResourceAmount(value);
                unit->SetResource(gPhysicsThread->FUN_005531c2(kFood, kIron));
            }
#ifdef PORT
            resource = unit->mResource;
            break;
#endif
            // there's no break: it's stone, always (docs/BUGS.md)
        case 2:
            resource = kStone;
            break;
        case 3:
            resource = kGold;
            break;
        case 4:
            resource = kWood;
            break;
        case 5:
            resource = kFood;
            break;
        case 6:
            resource = kIron;
            break;
        default:
            return;
        }
        if (complexUnit == NULL || complexUnit->GetState() != kStateGatherResource
            || complexUnit->mResource == resource) {
            unit->SetResourceAmount(value);
            unit->SetResource(resource);
        }
        break;
    }
    case 7:
        if (complexUnit != NULL) {
            S32 time;
            if (isInPercent)
                time = URound((KEPT)upgrade->mFlightTime * value * 0.01f);
            else
                time = value * (float)(1.0f / 0.001f) + 0.5f;
            if (how == 0)
                time += complexUnit->mFlightTime;
            else if (how == 1)
                time = complexUnit->mFlightTime - time;
            if (time < 0)
                time = 0;
            complexUnit->SetFlightTime(time);
        }
        break;
    case 9:
        if (complexUnit != NULL && complexUnit->GetClass()->mField_338 > 0) {
            if (isInPercent)
                value = URound((KEPT)unitClass->mField_338 * value * 0.01f);
            if (how == 0)
                value += complexUnit->mUnknown284;
            else if (how == 1)
                value = complexUnit->mUnknown284 - value;
            if (value < 0)
                value = 0;
            value -= complexUnit->mUnknown284;
            if (complexUnit->mUnknown284 + value > complexUnit->GetClass()->mField_338)
                value = complexUnit->GetClass()->mField_338 - complexUnit->mUnknown284;
            complexUnit->FUN_005e88c6(value, complexUnit->mUnknown288);
            if (complexUnit->mUnknown284 == complexUnit->GetClass()->mField_338) {
                complexUnit->FUN_004412d4(new EEUGLoadGarrison(complexUnit, garrison, false), 0);
                complexUnit->FUN_005efcf0(kStateWaitForGarrisonCost);
                complexUnit->GetClass()->FUN_0061ad41(complexUnit);
            }
        }
        break;
    case 10:
        if (complexUnit != NULL) {
            if (isInPercent)
                value = URound((KEPT)unitClass->GetAmmunition() * value * 0.01f);
            if (how == 0)
                value += complexUnit->mAmmunition;
            else if (how == 1)
                value = complexUnit->mAmmunition - value;
            if (value < 0)
                value = 0;
            complexUnit->SetAmmunition(value);
        }
        break;
    case 11:
        if (complexUnit != NULL)
            complexUnit->FUN_005efd6d(complexUnit->mAnimation, complexUnit->mModel.GetFrame(), value != 0);
        break;
    case 12:
        if (complexUnit != NULL) {
            if (isInPercent)
                value = URound((KEPT)upgrade->mReloadTime * value * 0.01f);
            if (how == 0)
                value += complexUnit->mReloadTime;
            else if (how == 1)
                value = complexUnit->mReloadTime - value;
            if (value < 0)
                value = 0;
            complexUnit->SetReloadTime(value);
        }
        break;
    case 13:
        if (complexUnit != NULL) {
            KEPT scale;
            if (isInPercent)
                scale = unitClass->GetField_e8() * value * 0.01f;
            else
                scale = value;
            if (how == 0)
                scale = complexUnit->mModel.GetScale() + scale;
            else if (how == 1)
                scale = complexUnit->mModel.GetScale() - scale;
            if (scale <= 0.0f)
                scale = 0.001f;
            complexUnit->mModel.SetScale(scale);
        }
        break;
    case 15:
        if (complexUnit != NULL) {
            if (isInPercent)
                value = URound((KEPT)unitClass->mField_1a8 * value * 0.01f);
            if (how == 0)
                value += complexUnit->mRottingAwayTime;
            else if (how == 1)
                value = complexUnit->mRottingAwayTime - value;
            if (value < 0)
                value = 0;
            complexUnit->SetRottingAwayTime(value);
        }
        break;
    case 14:
        if (complexUnit != NULL) {
            if (isInPercent)
                value = URound((KEPT)upgrade->mPower * value * 0.01f);
            if (how == 0)
                value += complexUnit->mPower;
            else if (how == 1)
                value = complexUnit->mPower - value;
            if (value < 0)
                value = 0;
            complexUnit->SetPower(value);
        }
        break;
    case 16:
        if (complexUnit != NULL)
            complexUnit->FUN_005eff65(value != 0, true, true);
        break;
    case 17:
    case 18:
    case 19:
        if (complexUnit != NULL) {
            if (how == 0)
                value += complexUnit->mUnknowncc[property - 17];
            else if (how == 1)
                value = complexUnit->mUnknowncc[property - 17] - value;
            if (value < 0)
                value = 0;
            complexUnit->mUnknowncc[property - 17] = value;
        }
        break;
    }
}

void EESMObject::FUN_005b8fb2(U32 object)
{
    std::vector<EESMObject *> chain;
    EESMObject *other = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mAmongObject);

    mAmongObject = object;
    if (EEWorld::DAT_00918300.mScenarioManager != NULL) {
        chain.push_back(this);
        EESMObject *none = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(0);
        for (other = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(object); other != NULL && other != none;
             other = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(other->mAmongObject)) {
            std::vector<EESMObject *>::iterator same = std::find(chain.begin(), chain.end(), other);
            if (same != chain.end()) {
                mAmongObject = 0;
                other = NULL;
                return;
            }
            chain.push_back(other);
        }
        mAmongObject = object;
    }
}

void EESMObject::FUN_005b90a3(const std::vector<U32> &units)
{
    mUnits = units;
}
