#include "EEAIPathSubSector.h"

#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEUCGate.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "RTSTile.h"
#include "UnitAIWords.h"

EEAIPathSubSector::EEAIPathSubSector()
{
    mSector = NULL;
    mContinent = 0;
    mArea = 0;
    mID = 0;
    mKind = 0;
    mPlayer = 0;
    mUnknown5c = false;
}

EEAIPathSubSector::~EEAIPathSubSector()
{
}

EEComplexUnit *EEAIPathSubSector::FUN_0042e814()
{
    EEComplexUnit *result = NULL;
    EEComplexUnit *unit;
    RTSTile *tile;
    RTSTUnitList *at;

    switch (mKind) {
    case 14:
        tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(mCenter.GetX(), mCenter.GetY());
        if (tile != NULL)
            for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
                if (unit != NULL && unit->mClass->mClassType == kClassGate) {
                    result = unit;
                    break;
                }
            }
        break;
    case 13:
        tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(mCenter.GetX(), mCenter.GetY());
        if (tile != NULL)
            for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
                if (unit != NULL && unit->mClass->mIsInSet9 && unit->mClass->mClassType != kClassGate) {
                    result = unit;
                    break;
                }
            }
        break;
    case 12:
        tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(mCenter.GetX(), mCenter.GetY());
        if (tile != NULL)
            for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
                if (unit != NULL && unit->GetPlayer()->GetPlayerNumber() != 0 && unit->mClass->mField_37c) {
                    result = unit;
                    break;
                }
            }
        break;
    case 5:
        tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mCenter);
        if (tile != NULL)
            for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
                if (unit != NULL && unit->GetPlayer()->GetPlayerNumber() == 0 && unit->mClass->mField_37c) {
                    result = unit;
                    break;
                }
            }
        break;
    case 4:
        tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mCenter);
        if (tile != NULL)
            for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
                if (unit != NULL && unit->mClass->mUnknown619) {
                    result = unit;
                    break;
                }
            }
        break;
    }
    return result;
}

bool EEAIPathSubSector::FUN_0042e988(U16 id, std::vector<SubSectorPair> &between)
{
    std::multimap<U16, SubSectorPair>::iterator at;
    if (mBetween.size() > 0) {
        std::multimap<U16, SubSectorPair>::iterator end = mBetween.upper_bound(id);
        for (at = mBetween.lower_bound(id); at != end; ++at)
            between.push_back((*at).second);
    }
    return false;
}

bool EEAIPathSubSector::FUN_0042e9de(U32 player)
{
    bool result = false;
    EEComplexUnit *gate = NULL;
    EEUCGate *gateClass = NULL;
    for (S32 i = mTiles.Size() - 1; i >= 0 && !result; i--) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(mTiles[i]);
        if (tile != NULL) {
            for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                EEUnit *unit = (EEUnit *)at->mUnit;
                if (unit != NULL && unit->mClass->mClassType == kClassGate) {
                    gate = unit->GetComplexUnit();
                    EEUnitClass *unitClass = gate->mClass;
                    gateClass = dynamic_cast<EEUCGate *>(unitClass);
                    break;
                }
            }
            if (gate != NULL && gate->mHitPoints > 0) {
                if (gateClass->FUN_00414bea(gate))
                    result = false;
                else if (gate->GetState() != kStateClosed)
                    result = true;
                else {
                    EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(player);
                    if ((other == gate->GetPlayer() || gate->GetPlayer()->mIsEnemy[other->GetPlayerNumber()] == 0) && !gate->mUnknown33c)
                        result = true;
                    else
                        result = false;
                }
            } else {
                result = true;
                break;
            }
        }
    }
    return result;
}
