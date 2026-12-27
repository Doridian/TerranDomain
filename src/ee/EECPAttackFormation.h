// EECPAttackFormation: how a part of a computer player's attack group stands
// (docs/COMPUTERPLAYER.md). It sorts the units by what they are, and gives each
// sort lines or circles of its own, its nodes. The classes' names are their RTTI's.
#ifndef EE_EECPATTACKFORMATION_H
#define EE_EECPATTACKFORMATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/U2DRectangle.h"
#include "EEFormation.h"

#include <map>
#include <vector>

class EECPAttackFormation;
class EECPAttackSubGroup;
class EECPAttackSubGroupUnit;
class EECPILocation;

typedef std::multimap<U32, EECPAttackSubGroupUnit *> UnitsByClass;      // by EEUnitClass::mIndex (our names)
typedef std::multimap<float, EECPAttackSubGroupUnit *> UnitsByRange;

// A subgroup's units by what they are (names of the maps: ours)
class EECPAttackFormationUnitAnalysis {
public:
    EECPAttackFormationUnitAnalysis();
    virtual ~EECPAttackFormationUnitAnalysis();

    UnitsByClass mShooters6;            // 4    those of family 6 that shoot
    UnitsByClass mRiders;               // 10   fast ones
    UnitsByClass mFighters;             // 1c   those that fight hand to hand
    UnitsByRange mShooters;             // 28
    UnitsByClass mProtected;            // 34   priests, prophets, heroes and those that are hurt
};

ASSERT_SIZE(EECPAttackFormationUnitAnalysis, 0x40);

// EECPAttackFormationNode::mFlags (our names)
enum {
    kNodeAside = 1,                     // the next one goes by the one before it
    kNodeMixesSizes = 4,
    kNodeHalfCircle = 8
};

// One line or circle of it
class EECPAttackFormationNode {
public:
    EECPAttackFormationNode();
    virtual ~EECPAttackFormationNode();

    void FUN_0045379a(EECPAttackFormation *formation);      // sends its units to their places

    // (our names)
    void SetIndex(S32 index) { mIndex = index; }
    bool IsHalfCircle() const { return (mFlags & kNodeHalfCircle) != 0; }

    std::vector<EECPAttackSubGroupUnit *> mUnits;   // 4    (our name)
    EEFormation *mFormation;                    // 14   (our name)
    U2DRectangle<float> mBounds;                // 18   where its units go (our name)
    GE3DPoint mLocation;                        // 28   (our name)
    GE3DPoint mUnknown34;                       // 34   nothing uses these three
    GE3DPoint mUnknown40;                       // 40
    GE3DPoint mUnknown4c;                       // 4c
    EEFormationKind mKind;                      // 58   (our name)
    EECPAttackFormationNode *mBefore;           // 5c   the one that it stands by (our name)
    S32 mUnknown60;                             // 60   on which side of it?
    U32 mFlags;                                 // 64   (our name)
    S32 mIndex;                                 // 68   among those of its sort (our name)
    float mUnknown6c;                           // 6c   how far apart?
    float mUnknown70;                           // 70
    float mUnknown74;                           // 74
    float mRadius;                              // 78   a circle's, at least (our name)
    bool mUnknown7c;                            // 7c   it has been sent
};

ASSERT_SIZE(EECPAttackFormationNode, 0x80);

class EECPAttackFormation {
public:
    EECPAttackFormation(EECPAttackSubGroup *group);
    virtual ~EECPAttackFormation();
    virtual void FUN_00451db0(EECPAttackFormationUnitAnalysis &analysis);   // sorts its group's units
    virtual void FUN_0045206d();                                            // makes its nodes anew
    virtual void FUN_00452c88(const EECPILocation &place, float facing);    // sends its units there
    virtual void FUN_00452d16();                                            // has no nodes any more
    virtual void FUN_00474e82(EECPAttackFormationNode *node, float facing) {}   // nothing
    virtual S32 FUN_0045204b(UnitsByClass &units);                          // how many stand in a line
    virtual void FUN_004520a6(EECPAttackFormationUnitAnalysis &analysis);   // makes the nodes: circles
    // three ways with lines, and the one with circles
    virtual void FUN_004520b2(EECPAttackFormationUnitAnalysis &analysis);
    virtual void FUN_0045218f(EECPAttackFormationUnitAnalysis &analysis);
    virtual void FUN_0045227d(EECPAttackFormationUnitAnalysis &analysis);
    virtual void FUN_00452361(EECPAttackFormationUnitAnalysis &analysis);
    // lines of units, perLine in each: the last one
    virtual EECPAttackFormationNode *FUN_004527fa(UnitsByRange &units, EECPAttackFormationNode *before, U32 flags, S32 side,
                                                  EEFormationKind kind, S32 perLine, float distance, bool mixesSizes,
                                                  bool sortsSizes);
    virtual EECPAttackFormationNode *FUN_0045289f(UnitsByClass &units, EECPAttackFormationNode *before, U32 flags, S32 side,
                                                  EEFormationKind kind, S32 perLine, float distance, bool mixesSizes,
                                                  bool sortsSizes);
    // circles of them: the last one
    virtual EECPAttackFormationNode *FUN_004524d5(UnitsByRange &units, EECPAttackFormationNode *before, U32 flags, S32 side,
                                                  EEFormationKind kind, S32 perLine, float distance, bool mixesSizes,
                                                  bool isHalf);
    virtual EECPAttackFormationNode *FUN_0045257a(UnitsByClass &units, EECPAttackFormationNode *before, U32 flags, S32 side,
                                                  EEFormationKind kind, S32 perLine, float distance, bool mixesSizes,
                                                  bool isHalf);

    U32 FUN_0040dd91() const { return mNodes.size(); }
    bool GetUnknown18() const { return mUnknown18; }    // (our name)

    std::vector<EECPAttackFormationNode *> mNodes;  // 4    (our name)
    EECPAttackSubGroup *mGroup;                 // 14
    bool mUnknown18;                            // 18   its units aren't forced to go
};

ASSERT_SIZE(EECPAttackFormation, 0x1c);

#endif
