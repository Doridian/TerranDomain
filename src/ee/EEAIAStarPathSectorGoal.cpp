#define U2DPOINT_INLINE     // the inline constructor of U2DPoint

#include "EEAIAStarPathSectorGoal.h"

#include "EEAIContinentManager.h"
#include "EEAIPathSector.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "RTSTile.h"

#include <algorithm>

EEAIAStarPathSectorGoal::EEAIAStarPathSectorGoal()
    : mSector(NULL), mAreas(NULL), mCount(0), mUnitID(-1), mPlayerNumber(0), mUnknowna0(0), mUnknowna2(0), mAreaKind(0),
      mContinent(0), mContinentKind(0), mArea(0), mOldAreaKind(0), mIsUpdate(false), mID(1)
{
}

EEAIAStarPathSectorGoal::~EEAIAStarPathSectorGoal()
{
}

void EEAIAStarPathSectorGoal::FUN_0041e8ec()
{
    mID = DAT_00917bc8.FUN_00425e8d();
    U16 id = mID;
    mTiles.reserve(mCount);
    EEAIAStarNode *node;
    for (node = mStorage->GetClosed(); node != NULL; node = node->mNext) {
        mStorage->GetSubSector(node->mX, node->mY) = id;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
    for (node = mStorage->GetOpen(); node != NULL; node = node->mNext) {
        mStorage->GetSubSector(node->mX, node->mY) = id;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
}

void EEAIAStarPathSectorGoal::FUN_0041e990()
{
    EEAIPathSubSector *subSector = new EEAIPathSubSector;
    std::sort(mTiles.begin(), mTiles.end());
    subSector->mSector = mSector;
    subSector->mID = mID;
    subSector->mContinent = mContinent;
    subSector->mArea = mArea;
    subSector->mTileCount = mCount;
    subSector->FUN_0042ec8b(mTiles);
    subSector->mKind = !mIsUpdate ? mOldAreaKind : mAreaKind;
    mSector->mSubSectors.insert(std::make_pair(subSector->mID, subSector));
    mCount = 0;
    mTiles.clear();
    mSubSectors.insert(std::make_pair(mID, subSector));
    mStorage->mBounds = mBounds;
    mUnitID = -1;
    mContinent = 0;
    mContinentKind = 0;
    mArea = 0;
    mOldAreaKind = 0;
    mUnknowna0 = 0;
    mPlayerNumber = 0;
    mAreaKind = 0;
}

bool EEAIAStarPathSectorGoal::FUN_0041d4a0(S32 x, S32 y, bool isEnd)
{
    RTSTile *tile = mMap->FUN_004039ac(x, y);
    bool result = false;
    if (tile != NULL) {
        if (mCount == 0) {
            mBounds.SetTopLeft(U2DPoint<S32>(x, y));
            mBounds.SetBottomRight(U2DPoint<S32>(x, y));
        }
        if (!mIsUpdate) {
            if (mArea != 0) {
                result = mArea == mAreas->GetArea(x, y);
                if (result) {
                    if (x >= mSectorBounds.GetLeft() && x <= mSectorBounds.GetRight() && y >= mSectorBounds.GetTop()
                        && y <= mSectorBounds.GetBottom())
                        result = true;
                    else
                        result = false;
                }
            } else {
                // no code, but less is inlined after it (docs/DECOMPILING.md)
                mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(),
                    mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(),
                    mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size(), mTiles.size();
                mArea = mAreas->GetArea(x, y);
                EEAIPathArea *area = DAT_00917bc8.GetArea(mArea);
                mContinent = area->mContinent;
                mOldAreaKind = area->mKind;
                EEAIAStarMachineBase *machine = dynamic_cast<EEAIAStarMachineBase *>(mStorage);
                switch (mOldAreaKind) {
                case kPathAreaCliff:
                case kPathAreaBuilding5:
                case kPathAreaOutside:
                case kPathAreaBuilding:
                case kPathAreaWall:
                case kPathAreaGate:
                    machine->mNoCorners = false;
                    break;
                default:
                    machine->mNoCorners = true;
                    break;
                }
                result = true;
            }
        } else
            result = FUN_0041ec45(tile, x, y, false);
        if (result) {
            mCount++;
            mBounds.Extend(U2DPoint<S32>(x, y));
        }
    }
    return result;
}

bool EEAIAStarPathSectorGoal::FUN_0041ec45(RTSTile *, S32 x, S32 y, bool isEnd)
{
    RTSTile *tile = mMap->FUN_004039ac(x, y);
    S32 unitID = -1;
    bool result = false;
    RTSTUnitList *at;
    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(x, y);
    if (mContinent != 0) {
        if (mContinentKind == continent->mKind && continent->mNumber == mContinent) {
            switch (mAreaKind) {
            case kPathAreaLand:
                if (tile->mTerrainType != kTerrainShallowWater) {
                    result = FUN_0042ca21(tile) == 0;
                    if (result) {
                        for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                            EEUnit *unit = (EEUnit *)at->mUnit;
                            if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                                && (unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource)) {
                                result = false;
                                break;
                            }
                        }
                    }
                }
                break;
            case kPathAreaDeepWater:
                result = tile->mTerrainType == kTerrainDeepWater && DAT_00917bc8.FUN_00425632(x, y) == 0;
                break;
            case kPathAreaCliff:
                if (tile->mTerrainType == kTerrainCliff)
                    result = true;
                break;
            case kPathAreaForest:
                result = FUN_0042ca21(tile) != 0;
                break;
            case kPathAreaBuilding5:
                if (FUN_0042ca21(tile) == 0) {
                    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                        EEUnit *unit = (EEUnit *)at->mUnit;
                        if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                            && (unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource)) {
                            unitID = unit->mUnitID;
                            break;
                        }
                    }
                    result = unitID == mUnitID;
                }
                break;
            case kPathAreaOutside:
                result = true;
                break;
            case kPathAreaShallow:
                if (tile->mTerrainType == kTerrainShallowWater && DAT_00917bc8.FUN_00425632(x, y) == 0) {
                    result = FUN_0042ca21(tile) == 0;
                    if (result) {
                        for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                            EEUnit *unit = (EEUnit *)at->mUnit;
                            if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                                && (unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource)) {
                                result = false;
                                break;
                            }
                        }
                    }
                }
                break;
            case kPathAreaShallowNegative:
                if (tile->mTerrainType == kTerrainShallowWater && DAT_00917bc8.FUN_00425632(x, y) < 0) {
                    result = FUN_0042ca21(tile) == 0;
                    if (result) {
                        for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                            EEUnit *unit = (EEUnit *)at->mUnit;
                            if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                                && (unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource)) {
                                result = false;
                                break;
                            }
                        }
                    }
                }
                break;
            case kPathAreaShallowPositive:
                if (tile->mTerrainType == kTerrainShallowWater && DAT_00917bc8.FUN_00425632(x, y) > 0) {
                    result = FUN_0042ca21(tile) == 0;
                    if (result) {
                        for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                            EEUnit *unit = (EEUnit *)at->mUnit;
                            if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                                && (unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource)) {
                                result = false;
                                break;
                            }
                        }
                    }
                }
                break;
            case kPathAreaDeepNegative:
                result = tile->mTerrainType == kTerrainDeepWater && DAT_00917bc8.FUN_00425632(x, y) < 0;
                break;
            case kPathAreaDeepPositive:
                result = tile->mTerrainType == kTerrainDeepWater && DAT_00917bc8.FUN_00425632(x, y) > 0;
                break;
            case kPathAreaBuilding:
                if (FUN_0042ca21(tile) == 0) {
                    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                        EEUnit *unit = (EEUnit *)at->mUnit;
                        if ((unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource)
                            && ((unit->mClass->mField_37c && !unit->FUN_005f3487())
                                || unit->mClass->mClassType == kClassGate)) {
                            unitID = unit->mUnitID;
                            break;
                        }
                    }
                    result = unitID == mUnitID;
                }
                break;
            case kPathAreaWall:
                if (FUN_0042ca21(tile) == 0) {
                    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                        EEUnit *unit = (EEUnit *)at->mUnit;
                        if (unit->mClass->mIsInSet9 && unit->mHitPoints > 0 && unit->mClass->mClassType != kClassGate
                            && unit->mPlayer->mPlayerNumber == mPlayerNumber && !unit->FUN_005f3487()) {
                            result = true;
                            break;
                        }
                        if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                            && (unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource))
                            break;
                    }
                }
                break;
            case kPathAreaGate:
                if (FUN_0042ca21(tile) == 0) {
                    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                        EEUnit *unit = (EEUnit *)at->mUnit;
                        if ((unit->mClass->mClassType == kClassGate && unit->mHitPoints > 0
                                && unit->mPlayer->mPlayerNumber == mPlayerNumber)
                            || ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                                && (unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource))) {
                            unitID = unit->mUnitID;
                            break;
                        }
                    }
                    result = unitID == mUnitID;
                }
                break;
            }
        }
        result = result && x >= mSectorBounds.GetLeft() && x <= mSectorBounds.GetRight() && y >= mSectorBounds.GetTop()
            && y <= mSectorBounds.GetBottom();
    } else {
        EEAIAStarMachineBase *machine = dynamic_cast<EEAIAStarMachineBase *>(mStorage);
        machine->mNoCorners = true;
        mContinent = continent->mNumber;
        mContinentKind = continent->mKind;
        mArea = DAT_00917bc8.FUN_005f84d8(U2DPoint<S32>(x, y));
        if (mContinentKind == kContinentLand) {
            if (tile->mTerrainType == kTerrainShallowWater) {
                S32 value = DAT_00917bc8.FUN_00425632(x, y);
                if (value < 0)
                    mAreaKind = kPathAreaShallowNegative;
                else if (value > 0)
                    mAreaKind = kPathAreaShallowPositive;
                else
                    mAreaKind = kPathAreaShallow;
            } else
                mAreaKind = kPathAreaLand;
            if (FUN_0042ca21(tile) != 0) {
                mUnknowna0 = mUnknowna2;
                mAreaKind = kPathAreaForest;
            } else {
                for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                    EEUnit *unit = (EEUnit *)at->mUnit;
                    if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                        && (unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource)) {
                        mUnitID = unit->mUnitID;
                        mAreaKind = kPathAreaBuilding;
                        mPlayerNumber = unit->mPlayer->mPlayerNumber;
                        if (machine != NULL)
                            machine->mNoCorners = false;
                        if (unit->mClass->mClassType == kClassGate)
                            mAreaKind = kPathAreaGate;
                        else if (unit->mClass->mIsInSet9)
                            mAreaKind = kPathAreaWall;
                        break;
                    }
                }
            }
        } else if (mContinentKind == kContinentWater) {
            S32 value = DAT_00917bc8.FUN_00425632(x, y);
            if (value < 0)
                mAreaKind = kPathAreaDeepNegative;
            else if (value > 0)
                mAreaKind = kPathAreaDeepPositive;
            else
                mAreaKind = kPathAreaDeepWater;
        } else if (mContinentKind == kContinentOutside) {
            mAreaKind = kPathAreaOutside;
            if (machine != NULL)
                machine->mNoCorners = false;
        } else if (mContinentKind == kContinentCliff) {
            mAreaKind = kPathAreaCliff;
            if (machine != NULL)
                machine->mNoCorners = false;
        }
        result = true;
    }
    result = result && mMap->IsOnEdge(x, y) == (mContinentKind == kContinentOutside);
    if (result) {
        EEAIPathArea *area = DAT_00917bc8.FUN_00425f16(U2DPoint<S32>(x, y));
        if (area == NULL || area->mKind != mAreaKind)
            mChangedTiles.push_back(U2DPoint<S32>(x, y));
    }
    return result;
}
