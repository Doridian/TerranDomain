#define U2DPOINT_INLINE     // the inline constructor of U2DPoint

#include "EEAIAStarPathAreaGoal.h"

#include "EEAIContinentManager.h"
#include "EEInfluenceTable.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "RTSTile.h"
#include "UnitClassRows.h"

#include <set>


EEAIAStarPathAreaGoal::EEAIAStarPathAreaGoal()
    : mTileAreas(NULL), mUnitID(-1), mPlayerNumber(0), mCount(0), mTreeCount1(0), mTreeCount2(0),
      mTreeCount3(0), mContinent(0), mContinentKind(0), mForest(0), mAreaKind(0), mWhat(kFindAreas), mNumber(0), mNextForest(1), mNextArea(1)
{
}

EEAIAStarPathAreaGoal::~EEAIAStarPathAreaGoal()
{
}

void EEAIAStarPathAreaGoal::FUN_0041b3dc()
{
    U16 id = mNextArea;
    mTiles.reserve(mCount);
    EEAIAStarNode *node;
    for (node = mStorage->GetClosed(); node != NULL; node = node->mNext) {
        mStorage->GetArea(node->mX, node->mY) = id;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
    for (node = mStorage->GetOpen(); node != NULL; node = node->mNext) {
        mStorage->GetArea(node->mX, node->mY) = id;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
}

void EEAIAStarPathAreaGoal::FUN_0041b470()
{
    if (mWhat == kFindAreas) {
        EEAIPathArea *area = new EEAIPathArea;
        area->mID = mNextArea;
        area->mContinent = mContinent;
        area->mType = kAreaPath;
        area->mKind = mAreaKind;
        area->FUN_00411242(mTiles);
        area->FUN_004112a0(EEWorld::DAT_00918300.mInfluence);
        mAreas.insert(std::make_pair(mNextArea, area));
        mNextArea++;
        if (mAreaKind == kPathAreaForest) {
            EEAIForest *forest = new EEAIForest;
            forest->mNumber = mNextForest;
            forest->mContinent = mContinent;
            forest->mType = kAreaForest;
            forest->FUN_00411242(mTiles);
            forest->FUN_004112a0(EEWorld::DAT_00918300.mInfluence);
            forest->mTreeCounts[0] = mTreeCount1;
            forest->mTreeCounts[2] = mTreeCount3;
            forest->mTreeCounts[1] = mTreeCount2;
            forest->FUN_0042ca9d();
            mForests.insert(std::make_pair(mNextForest, forest));
            mNextForest++;
        } else if (mAreaKind == kPathAreaBuilding)
            area->mUnitID = mUnitID;
    } else {
        mNumber++;
        FUN_0041b8a6();
    }
    mStorage->mBounds = mBounds;
    mTiles.clear();
    mCount = 0;
    mContinentKind = 0;
    mUnitID = -1;
    mContinent = 0;
    mForest = 0;
    mAreaKind = 0;
    mTreeCount1 = 0;
    mTreeCount2 = 0;
    mTreeCount3 = 0;
}

bool EEAIAStarPathAreaGoal::FUN_0041b627(RTSTile *tile, EEMap *map, S32 x, S32 y, unsigned char *kind, bool isShallowWater)
{
    bool result = false;
    if (tile != NULL) {
        if (*kind != 0) {
            switch (*kind) {
            case kContinentOutside:
                result = map->IsOnEdge(x, y);
                break;
            case kContinentCliff:
                result = tile->mTerrainType == kTerrainCliff && !map->IsOnEdge(x, y);
                break;
            case kContinentWater:
                if ((tile->mTerrainType == kTerrainDeepWater || tile->mTerrainType == kTerrainShallowWater)
                    && !map->IsOnEdge(x, y)) {
                    result = true;
                    if (tile->mTerrainType == kTerrainShallowWater && tile->mFirstUnit != NULL) {
                        EEAIPathArea *area = DAT_00917bc8.FUN_00425f16(U2DPoint<S32>(x, y));
                        if (area != NULL) {
                            switch (area->mKind) {
                            case kPathAreaDeepWater:
                            case kPathAreaShallow:
                            case kPathAreaShallowNegative:
                            case kPathAreaShallowPositive:
                            case kPathAreaDeepNegative:
                            case kPathAreaDeepPositive:
                                break;
                            case kPathAreaBuilding: {
                                result = false;
                                RTSTUnitList *at;
                                for (at = tile->mFirstUnit; at != NULL && !result; at = at->mNext) {
                                    EEUnit *unit = (EEUnit *)at->mUnit;
                                    result = (unit->mClass->mIndex == kDock || unit->mClass->mIndex == kNavalYard)
                                        && unit->mHitPoints > 0 && !unit->FUN_005f3487();
                                }
                                break;
                            }
                            default:
                                result = false;
                                break;
                            }
                        }
                    }
                } else
                    result = false;
                break;
#ifdef PORT
            case kContinentSpace:
                result = tile->mTerrainType == kTerrainSpace && !map->IsOnEdge(x, y);
                break;
#endif
            case kContinentLand:
#ifdef PORT
                if (tile->mTerrainType == kTerrainSpace)
                    break;
#endif
                if (tile->mTerrainType != kTerrainDeepWater && tile->mTerrainType != kTerrainCliff && !map->IsOnEdge(x, y))
                    result = FUN_0042ca21(tile) == 0;
                else
                    result = false;
                break;
            }
        } else {
            switch (tile->mTerrainType) {
            case kTerrainDeepWater:
                *kind = kContinentWater;
                break;
            case kTerrainCliff:
                *kind = 9;                                      // not kContinentCliff: nothing else belongs to it then
                break;
#ifdef PORT
            case kTerrainSpace:
                *kind = kContinentSpace;
                break;
#endif
            case kTerrainShallowWater:
                *kind = isShallowWater ? kContinentWater : kContinentLand;
                break;
            default:
                *kind = kContinentLand;
                break;
            }
            if (map->IsOnEdge(x, y))
                *kind = kContinentOutside;
            result = true;
        }
    }
    return result;
}

void EEAIAStarPathAreaGoal::FUN_0041b8a6()
{
    std::set<EEAIPathArea *> areas;
    std::set<EEAIPathArea *>::iterator at;
    EEAIPathArea *area = NULL;
    for (S32 i = mTiles.size() - 1; i >= 0; i--) {
        area = FUN_0041c55f(mTiles[i].GetX(), mTiles[i].GetY());
        areas.insert(area);
        if (mWhat == kFindShipAreas)
            area->mShipArea = mNumber;
        else
            area->mLandArea = mNumber;
    }
    for (at = areas.begin(); at != areas.end(); ++at) {
        EEAIContinent *continent = ((const EEAIContinentManager &)DAT_00917bc8).mContinents[(*at)->mContinent];
        if (continent != NULL) {
            if (mWhat == kFindShipAreas)
                continent->FUN_0041c463(mNumber);
            else
                continent->FUN_0041c402(mNumber);
        }
    }
}

bool EEAIAStarPathAreaGoal::FUN_0041d4a0(S32 x, S32 y, bool isEnd)
{
    RTSTile *tile = mMap->FUN_004039ac(x, y);
    S32 unitID = -1;
    bool result = false;
    RTSTUnitList *at;
    if (tile != NULL) {
    if (mWhat == kFindAreas) {
        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(x, y);
        if (mContinent != 0) {
            if (mContinentKind == continent->mKind && mContinent == continent->mNumber) {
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
                    result = tile->mTerrainType == kTerrainDeepWater && DAT_00917bc8.GetShoreValue(x, y) == 0;
                    break;
                case kPathAreaCliff:
                    result = tile->mTerrainType == kTerrainCliff;
                    break;
#ifdef PORT
                case kPathAreaSpace:
                    result = tile->mTerrainType == kTerrainSpace;
                    break;
#endif
                case kPathAreaForest: {
                    S32 tree = FUN_0042ca21(tile);
                    result = tree != 0;
                    if (result) {
                        switch (tree) {
                        case 1:
                            mTreeCount1++;
                            break;
                        case 2:
                            mTreeCount2++;
                            break;
                        case 3:
                            mTreeCount3++;
                            break;
                        }
                    }
                    break;
                    }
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
                    if (tile->mTerrainType == kTerrainShallowWater && DAT_00917bc8.GetShoreValue(x, y) == 0) {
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
                    if (tile->mTerrainType == kTerrainShallowWater && DAT_00917bc8.GetShoreValue(x, y) < 0) {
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
                    if (tile->mTerrainType == kTerrainShallowWater && DAT_00917bc8.GetShoreValue(x, y) > 0) {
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
                    result = tile->mTerrainType == kTerrainDeepWater && DAT_00917bc8.GetShoreValue(x, y) < 0;
                    break;
                case kPathAreaDeepPositive:
                    result = tile->mTerrainType == kTerrainDeepWater && DAT_00917bc8.GetShoreValue(x, y) > 0;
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
                            if ((unit->mHitPoints > 0 || unit->mClass->mClassType == kClassResource)
                                && ((unit->mClass->mClassType == kClassGate && unit->mPlayer->mPlayerNumber == mPlayerNumber)
                                    || ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate)
                                        && !unit->FUN_005f3487()))) {
                                unitID = unit->mUnitID;
                                break;
                            }
                        }
                        result = unitID == mUnitID;
                    }
                    break;
                }
            }
        } else {
            EEAIAStarMachineBase *machine = dynamic_cast<EEAIAStarMachineBase *>(mStorage);
            if (machine != NULL)
                machine->mNoCorners = true;
            mBounds.SetTop(y);
            mBounds.SetLeft(x);
            mBounds.SetBottom(y);
            mBounds.SetRight(x);
            mContinent = continent->mNumber;
            mContinentKind = continent->mKind;
            if (mContinentKind == kContinentLand) {
                if (tile->mTerrainType == kTerrainShallowWater) {
                    S32 value = DAT_00917bc8.GetShoreValue(x, y);
                    if (value < 0)
                        mAreaKind = kPathAreaShallowNegative;
                    else if (value > 0)
                        mAreaKind = kPathAreaShallowPositive;
                    else
                        mAreaKind = kPathAreaShallow;
                } else
                    mAreaKind = kPathAreaLand;
                S32 tree = FUN_0042ca21(tile);
                if (tree != 0) {
                    mForest = mNextForest;
                    mAreaKind = kPathAreaForest;
                    if (machine != NULL)
                        machine->mNoCorners = false;
                    switch (tree) {
                    case 1:
                        mTreeCount1++;
                        break;
                    case 2:
                        mTreeCount2++;
                        break;
                    case 3:
                        mTreeCount3++;
                        break;
                    }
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
                S32 value = DAT_00917bc8.GetShoreValue(x, y);
                if (value < 0)
                    mAreaKind = kPathAreaDeepNegative;
                else if (value > 0)
                    mAreaKind = kPathAreaDeepPositive;
                else
                    mAreaKind = kPathAreaDeepWater;
#ifdef PORT
            } else if (mContinentKind == kContinentSpace) {
                mAreaKind = kPathAreaSpace;
#endif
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
    } else {
        if (mCount == 0) {
            mBounds.SetTop(y);
            mBounds.SetLeft(x);
            mBounds.SetBottom(y);
            mBounds.SetRight(x);
        }
        result = FUN_0041c26d(tile, x, y, false);
    }
    if (result) {
        mCount++;
        mBounds.Extend(U2DPoint<S32>(x, y));
    }
    }
    return result;
}

bool EEAIAStarPathAreaGoal::FUN_0041c26d(RTSTile *tile, S32 x, S32 y, bool isEnd)
{
    return FUN_0041b627(tile, mMap, x, y, &mContinentKind, true);
}

EEAIPathArea *EEAIAStarPathAreaGoal::FUN_0041c55f(U32 x, U32 y) const
{
    return x < mWidth && y < mWidth ? mTileAreas[x * mWidth + y] : NULL;
}
