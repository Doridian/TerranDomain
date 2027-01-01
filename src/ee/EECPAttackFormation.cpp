#define GE3DPOINT_ASSIGN_IMPORTED
#define U2DPOINT_INLINE
#include "EECPAttackFormation.h"

#include "EECPAttackCommander.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPILocation.h"
#include "EEComplexUnit.h"
#include "EEFCircle.h"
#include "EEPhysics.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EmpireEarth.h"
#include "UnitFamilies.h"
#include "../common/Fixes.h"

#include <algorithm>

const S32 kFamily6 = 6;                         // EEUnitClass::mField_224
const S32 kFamily24 = 24;
const float kLeastHitPoints = 0.45f;            // of all it can have
const float kLeastRange = 1.0f;                 // of one that shoots
const float kLeastSpeed = 1.0f;                 // of a rider
const float kSmall = 0.6f;                      // units
static const float kLeastSize = 0.5f;

#define MAX(a, b) ((a) > (b) ? (a) : (b))

// What shoots farthest first, and of these what has fewer hit points
struct ByRangeAndHitPoints {
    bool operator()(EECPAttackSubGroupUnit *left, EECPAttackSubGroupUnit *right) const
    {
        KEPT leftRange = left->mUnit->mUpgrade->GetRange();
        KEPT rightRange = right->mUnit->mUpgrade->GetRange();
        bool isFirst = false;

        if (leftRange > rightRange)
            isFirst = true;
        else if (leftRange == rightRange && left->mUnit->mHitPoints < right->mUnit->mHitPoints)
            isFirst = true;
        return isFirst;
    }
};

EECPAttackFormation::EECPAttackFormation(EECPAttackSubGroup *group) : mUnknown18(false)
{
    mGroup = group;
    if (mGroup != NULL)
        mGroup->Reference();
}

EECPAttackFormation::~EECPAttackFormation()
{
    EECPAttackFormation::FUN_00452d16();
    if (mGroup != NULL)
        mGroup->Dereference();
}

void EECPAttackFormation::FUN_00451db0(EECPAttackFormationUnitAnalysis &analysis)
{
    UnitsByClass::iterator at;
    UnitsByClass::iterator rider;
    EECPAttackSubGroupUnit *unit;

    for (U32 i = 0; i < mGroup->FUN_00409870(); i++) {
        unit = mGroup->FUN_004098ac(i);
        EEUnitClass *unitClass = unit->mUnit->mClass;

        // the division is one of whole numbers: any unit that is hurt has less
        bool isProtected = unitClass->mClassType == kClassLandPriest || unitClass->mClassType == kClassNavalPriest ||
                           unitClass->mClassType == kClassHelicopterPriest || unitClass->mField_224 == kFamilyHero ||
                           unit->mUnknown80 &&
                               (KEPT)(unit->mUnit->mHitPoints / unit->mUnit->mUpgrade->mHitPoints) < kLeastHitPoints;
#ifdef PORT
        if (IsFixed(kFixHurtUnitsAreProtected) && isProtected && unit->mUnit->mHitPoints >= kLeastHitPoints * unit->mUnit->mUpgrade->mHitPoints)
            isProtected = unitClass->mClassType == kClassLandPriest || unitClass->mClassType == kClassNavalPriest
                || unitClass->mClassType == kClassHelicopterPriest || unitClass->mField_224 == kFamilyHero;
#endif

        if (isProtected)
            analysis.mProtected.insert(std::make_pair(unitClass->GetIndex(), unit));
        else if (unitClass->mIsInSet6e && unit->mUnit->mUpgrade->GetSpeed() > kLeastSpeed && unitClass->mField_224 != kFamily24)
            analysis.mRiders.insert(std::make_pair(unitClass->GetIndex(), unit));
        else if (unit->mUnit->mUpgrade->GetRange() > kLeastRange) {
            if (unitClass->mField_224 != kFamily6)
                analysis.mShooters.insert(std::make_pair(unit->mUnit->mUpgrade->GetRange(), unit));
            else
                analysis.mShooters6.insert(UnitsByClass::value_type(unitClass->GetIndex(), unit));
        } else
            analysis.mFighters.insert(UnitsByClass::value_type(unitClass->GetIndex(), unit));
    }
    if (analysis.mRiders.size() > 0 && analysis.mRiders.size() < 2) {
        for (rider = analysis.mRiders.begin(); rider != analysis.mRiders.end(); ++rider) {
            EECPAttackSubGroupUnit *unit = rider->second;

            analysis.mFighters.insert(UnitsByClass::value_type(unit->mUnit->mClass->GetIndex(), unit));
        }
        analysis.mRiders.clear();
    }
    // these aren't taken out of the first map: such a unit is in two (docs/BUGS.md)
    if (analysis.mShooters6.size() > 0 && analysis.mShooters6.size() < 2)
        for (at = analysis.mShooters6.begin(); at != analysis.mShooters6.end(); ++at) {
            EECPAttackSubGroupUnit *unit = at->second;

            analysis.mShooters.insert(UnitsByRange::value_type(unit->mUnit->mUpgrade->GetRange(), unit));
#ifdef PORT
            if (IsFixed(kFixHurtUnitsAreProtected)) {
                analysis.mShooters6.clear();        // the only one
                break;
            }
#endif
        }
}

S32 EECPAttackFormation::FUN_0045204b(UnitsByClass &units)
{
    S32 count = 3;

    if (units.size() > 0) {
        if (units.size() > 11)
            count = 5;
        else if (units.size() > 9)
            count = 4;
    }
    return count;
}

void EECPAttackFormation::FUN_0045206d()
{
    EECPAttackFormationUnitAnalysis analysis;

    FUN_00452d16();
    FUN_00451db0(analysis);
    FUN_004520a6(analysis);
}

void EECPAttackFormation::FUN_004520a6(EECPAttackFormationUnitAnalysis &analysis)
{
    FUN_00452361(analysis);
}

void EECPAttackFormation::FUN_004520b2(EECPAttackFormationUnitAnalysis &analysis)
{
    EECPAttackFormationNode *node = NULL;

    if (analysis.mShooters6.size() > 0)
        node = FUN_0045289f(analysis.mShooters6, NULL, 2, 2, kFormationShortLine, 6, 1.0f, analysis.mShooters6.size() >= 6, false);
    if (analysis.mFighters.size() > 0)
        node = FUN_0045289f(analysis.mFighters, node, 0, 2, kFormationShortLine, 8, 1.0f, true, true);
    if (analysis.mRiders.size() > 0) {
        S32 isDeep = gPhysicsThread->FUN_005531c2(0, 1);

        FUN_0045289f(analysis.mRiders, node, 1, 3, isDeep ? kFormationDeepWedge : kFormationShallowWedge, 7, 1.25f, false, false);
    }
    if (analysis.mShooters.size() > 0) {
        S32 side;
        EEFormationKind kind;

        if (analysis.mShooters.size() > 6) {
            side = 2;
            kind = kFormationShortLine;
        } else {
            side = 3;
            kind = kFormationShallowWedge;
        }
        FUN_004527fa(analysis.mShooters, node, 0, side, kind, 6, 1.5f, true, true);
    }
}

void EECPAttackFormation::FUN_0045218f(EECPAttackFormationUnitAnalysis &analysis)
{
    UnitsByClass::iterator at;
    UnitsByClass::iterator rider;
    EECPAttackFormationNode *node = NULL;

    for (at = analysis.mShooters6.begin(); at != analysis.mShooters6.end(); ++at) {
        EECPAttackSubGroupUnit *unit = at->second;

        analysis.mShooters.insert(UnitsByRange::value_type(unit->mUnit->mUpgrade->GetRange(), unit));
    }
    for (rider = analysis.mRiders.begin(); rider != analysis.mRiders.end(); ++rider)
        analysis.mFighters.insert(*rider);
    if (analysis.mFighters.size() > 0)
        node = FUN_0045289f(analysis.mFighters, NULL, 0, 2, kFormationShortLine, 0, 1.0f, false, true);
    if (analysis.mShooters.size() > 0) {
        S32 isDeep = gPhysicsThread->FUN_005531c2(0, 1);

        FUN_004527fa(analysis.mShooters, node, 0, 3, isDeep ? kFormationDeepWedge : kFormationShallowWedge, 0, 2.0f, false, false);
    }
}

void EECPAttackFormation::FUN_0045227d(EECPAttackFormationUnitAnalysis &analysis)
{
    EECPAttackFormationNode *node = NULL;

    if (analysis.mFighters.size() > 0)
        node = FUN_0045289f(analysis.mFighters, NULL, 0, 2, kFormationShortLine, 0, 1.0f, true, true);
    if (analysis.mRiders.size() > 0) {
        EECPAttackFormationNode *last = node;

        if (mNodes.size() > 0)
            node = mNodes[0];
        FUN_0045289f(analysis.mRiders, node, 1, 1, kFormationLooseLine, analysis.mRiders.size(), 1.0f, false, false);
        node = last;
    }
    if (analysis.mShooters6.size() > 0) {
        S32 isShort = gPhysicsThread->FUN_005531c2(0, 1);

        node = FUN_0045289f(analysis.mShooters6, node, 2, 2, isShort ? kFormationShortLine : kFormationLooseLine, 0, 1.0f, true, false);
    }
    if (analysis.mShooters.size() > 0) {
        S32 isShort = gPhysicsThread->FUN_005531c2(0, 1);

        FUN_004527fa(analysis.mShooters, node, 0, 2, isShort ? kFormationShortLine : kFormationLooseLine, 0, 1.0f, true, true);
    }
}

void EECPAttackFormation::FUN_00452361(EECPAttackFormationUnitAnalysis &analysis)
{
    UnitsByClass others;
    float radius = 0.0f;
    UnitsByClass::iterator at;
    EECPAttackFormationNode *node = NULL;
    bool isHalf = gPhysicsThread->FUN_005531c2(0, 1) != 0;

    if (analysis.mProtected.size() > 0) {
        node = FUN_0045257a(analysis.mProtected, NULL, 0, 4, kFormationOutwardCircle, 0, 0.0f, false, isHalf);
        radius = (node != NULL ? node->mRadius : 1.0f) + 1.5f;
    }
    if (analysis.mShooters.size() > 0) {
        node = FUN_004524d5(analysis.mShooters, node, 0, 4, kFormationOutwardCircle, 0, radius, false, isHalf);
        radius = (node != NULL ? node->mRadius : 1.0f) + 1.0f;
    }
    for (at = analysis.mShooters6.begin(); at != analysis.mShooters6.end(); ++at)
        others.insert(*at);
    for (at = analysis.mFighters.begin(); at != analysis.mFighters.end(); ++at)
        others.insert(*at);
    for (at = analysis.mRiders.begin(); at != analysis.mRiders.end(); ++at)
        others.insert(*at);
    if (others.size() > 0)
        FUN_0045257a(others, node, 0, 4, kFormationOutwardCircle, 0, radius, false, isHalf);
}

EECPAttackFormationNode *EECPAttackFormation::FUN_004524d5(UnitsByRange &units, EECPAttackFormationNode *before, U32 flags,
                                                           S32 side, EEFormationKind kind, S32 perLine, float distance,
                                                           bool mixesSizes, bool isHalf)
{
    UnitsByClass byClass;
    UnitsByRange::iterator at;

    for (at = units.begin(); at != units.end(); ++at) {
        EECPAttackSubGroupUnit *unit = at->second;

        byClass.insert(UnitsByClass::value_type(unit->mUnit->mClass->mIndex, unit));
    }
    return FUN_0045257a(byClass, before, flags, side, kind, perLine, distance, mixesSizes, isHalf);
}

EECPAttackFormationNode *EECPAttackFormation::FUN_0045257a(UnitsByClass &units, EECPAttackFormationNode *before, U32 flags,
                                                           S32 side, EEFormationKind kind, S32 perLine, float distance,
                                                           bool mixesSizes, bool isHalf)
{
    UnitsByClass::iterator at;
    std::vector<EECPAttackSubGroupUnit *> left;
    std::vector<EEFormationSlot> slots;
    float radius = 1.0f;
    EECPAttackFormationNode *node = NULL;
    S32 index = 0;
    EECPAttackFormationNode *last = before;

#ifdef PORT
    if (IsFixed(kFixCirclesAreAroundEachOther) && distance > radius)
        radius = distance;
#endif
    if (units.size() > 0) {
        left.reserve(units.size());
        for (at = units.begin(); at != units.end(); ++at)
            left.push_back(at->second);
        if (left.size() > 0) {
            S32 perCircle = left.size();

            std::sort(left.begin(), left.end(), ByRangeAndHitPoints());
            while (!left.empty()) {
                node = new EECPAttackFormationNode;
                node->mUnknown60 = side;
                node->mKind = kind;
                node->mBefore = last;
                node->mFlags = flags;
                node->mUnknown6c = distance;
                node->SetIndex(index++);
                node->mRadius = radius;
                if (mixesSizes)
                    node->mFlags |= kNodeMixesSizes;
                if (!(node->mFlags & kNodeAside))
                    last = node;

                S32 count = perCircle < (S32)left.size() ? perCircle : left.size();
                float size = kLeastSize;

                for (S32 i = count - 1; i >= 0; i--) {
                    node->mUnits.push_back(left.back());
                    size = MAX(left[i]->mUnit->mClass->mOuterCollisionSphere, size);
                    left.pop_back();
                }

                KEPT around = node->mUnits.size() * size * 0.15915494f;        // by 2 * pi

#ifdef PORT
                // as wide as it gets, for the next one
                if (IsFixed(kFixCirclesAreAroundEachOther) && around > node->mRadius)
                    node->mRadius = around;
#endif
                radius = MAX(radius + size, around);
                if (isHalf)
                    node->mFlags |= kNodeHalfCircle;
                mNodes.push_back(node);
            }
        }
    }
    return node;
}

EECPAttackFormationNode *EECPAttackFormation::FUN_004527fa(UnitsByRange &units, EECPAttackFormationNode *before, U32 flags,
                                                           S32 side, EEFormationKind kind, S32 perLine, float distance,
                                                           bool mixesSizes, bool sortsSizes)
{
    UnitsByClass byClass;
    UnitsByRange::iterator at;

    for (at = units.begin(); at != units.end(); ++at) {
        EECPAttackSubGroupUnit *unit = at->second;

        byClass.insert(UnitsByClass::value_type(unit->mUnit->mClass->mIndex, unit));
    }
    return FUN_0045289f(byClass, before, flags, side, kind, perLine, distance, mixesSizes, sortsSizes);
}

EECPAttackFormationNode *EECPAttackFormation::FUN_0045289f(UnitsByClass &units, EECPAttackFormationNode *before, U32 flags,
                                                           S32 side, EEFormationKind kind, S32 perLine, float distance,
                                                           bool mixesSizes, bool sortsSizes)
{
    typedef std::pair<U32, EECPAttackSubGroupUnit *> Entry;

    std::vector<Entry> littleOnes;
    std::vector<Entry> bigOnes;
    UnitsByClass::iterator at;
    std::vector<Entry> left;
    EECPAttackFormationNode *node = NULL;
    EECPAttackFormationNode *last = before;
    S32 most = perLine;
    S32 index = 0;

    if (sortsSizes || mixesSizes) {
        for (at = units.begin(); at != units.end(); ++at)
            if (at->second->mUnit->mClass->mInnerCollisionSphere < kSmall)
                littleOnes.push_back(*at);
            else
                bigOnes.push_back(*at);
        left.resize(littleOnes.size() + bigOnes.size());

        // one or two small ones, then a large one
        U32 i = 0;

        while (i < left.size()) {
            bool isAny = false;

            if (littleOnes.size() > 0) {
                left[i] = littleOnes.back();
                i++;
                littleOnes.pop_back();
                isAny = true;
                if (mixesSizes && littleOnes.size() > 0) {
                    left[i] = littleOnes.back();
                    i++;
                    littleOnes.pop_back();
                }
            }
            if (bigOnes.size() > 0) {
                left[i] = bigOnes.back();
                i++;
                bigOnes.pop_back();
                isAny = true;
            }
            if (!isAny)
                break;
        }
    } else
        for (at = units.begin(); at != units.end(); ++at)
            left.push_back(*at);

    if (left.size() > 0) {
        if (perLine == 0)
            most = FUN_0045204b(units);
        while (left.size() > 0) {
            node = new EECPAttackFormationNode;
            node->mUnknown60 = side;
            node->mKind = kind;
            node->mBefore = last;
            node->mFlags = flags;
            node->mUnknown6c = distance;
            node->SetIndex(index++);
            if (mixesSizes)
                node->mFlags |= kNodeMixesSizes;
            if (!(node->mFlags & kNodeAside))
                last = node;

            S32 count = most < (S32)left.size() ? most : left.size();
            std::vector<Entry>::iterator next = left.begin();

            while (next != left.end() && count > 0) {
                node->mUnits.push_back(next->second);
                if (mixesSizes && next->second->mUnit->mClass->mField_208) {
                    next = left.erase(next);
                    if (next != left.end() && next->second->mUnit->mClass->mField_208) {
                        node->mUnits.push_back(next->second);
                        next = left.erase(next);
                    }
                } else
                    next = left.erase(next);
                count--;
            }
            mNodes.push_back(node);
        }
    }
    return node;
}

void EECPAttackFormation::FUN_00452c88(const EECPILocation &place, float facing)
{
    for (U32 i = 0; i < mNodes.size(); i++) {
        GE3DPoint to;

        to.SetX((KEPT)place.mTile.GetX() + 0.5f);
        to.SetY((KEPT)place.mTile.GetY() + 0.5f);
        to.SetZ(0.0f);
        mNodes[i]->mLocation.Copy(to);
        FUN_00474e82(mNodes[i], facing);
        mNodes[i]->FUN_0045379a(this);
        mNodes[i]->mUnknown7c = true;
    }
}

void EECPAttackFormation::FUN_00452d16()
{
    for (S32 i = mNodes.size() - 1; i >= 0; i--)
        delete mNodes[i];
    mNodes.clear();
}

EECPAttackFormationUnitAnalysis::EECPAttackFormationUnitAnalysis()
{
}

EECPAttackFormationUnitAnalysis::~EECPAttackFormationUnitAnalysis()
{
}

EECPAttackFormationNode::EECPAttackFormationNode()
    : mFormation(NULL), mKind(kFormationShortLine), mBefore(NULL), mUnknown60(0), mFlags(0), mIndex(0), mUnknown6c(1.0f),
      mUnknown70(0.0f), mUnknown74(0.0f), mRadius(0.0f), mUnknown7c(false)
{
}

EECPAttackFormationNode::~EECPAttackFormationNode()
{
    if (mFormation != NULL)
        mFormation->Dereference();
}

void EECPAttackFormationNode::FUN_0045379a(EECPAttackFormation *formation)
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEFormationSlot> slots;
    bool isAtSea = formation->mGroup->mPassable.mIsPassable[2];

    if (mUnits.size() > 0) {
        if (mFormation != NULL)
            mFormation->Dereference();

        EEFormation *made = EEFormation::FUN_004d7cfc(mKind);

        mFormation = made;
        if (made != NULL) {
            if (mKind == kFormationInwardCircle || mKind == kFormationOutwardCircle) {
                EEFCircle *circle = dynamic_cast<EEFCircle *>(made);

                if (circle != NULL) {
                    if (IsHalfCircle())
                        circle->mHalfTurn = 1.5707964f;
                    circle->SetLeastRadius(mRadius);
                }
            }
            mBounds.SetTopLeft(mLocation.GetY(), mLocation.GetX());
            mBounds.SetBottomRight(mLocation.GetY(), mLocation.GetX());
            units.resize(mUnits.size(), NULL);
            for (S32 i = mUnits.size() - 1; i >= 0; i--)
                units[i] = mUnits[i]->GetUnit();
            made->SetLocation(mLocation);
            made->FUN_004d7235(units, slots);
            formation->mGroup->mGroup->mCommander->mUpdated += slots.size();
            for (U32 slot = 0; slot < slots.size(); slot++) {
                if (isAtSea)
                    slots[slot].mUnit->mUnknown2dc = (S32)((KEPT)slot / slots.size() * 4.0f);

                EEUGLocation *goal = new EEUGLocation(slots[slot].mLocation, true, !formation->GetUnknown18(), true,
                                                      slots[slot].mFacing, false, 0);

                if (!formation->mGroup->FUN_0045cbea(slots[slot].mUnit, goal, false, kGroupState8000))
                    delete goal;
                mBounds.Extend(U2DPoint<float>(slots[slot].mLocation.GetX(), slots[slot].mLocation.GetY()));
            }
            mUnknown7c = true;
        }
    }
}
