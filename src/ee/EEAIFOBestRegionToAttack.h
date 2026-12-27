// EEAIFOBestRegionToAttack: how good a place is to attack for a group, from
// where it is. These two are what is left of them: every place is worth the
// same to both, so the order that the places come in decides
// (EECPIntelligencePlayerFile::FUN_0047d258). The names are the RTTI's.
#ifndef EE_EEAIFOBESTREGIONTOATTACK_H
#define EE_EEAIFOBESTREGIONTOATTACK_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <map>

class EECPAttackSubGroup;
class EECPILocation;
class EEComplexUnit;

// Two units with how strong their player is where they are: the strongest
// first. Of buildings of class type 19 the weakest; one of these and another
// come before each other (docs/BUGS.md).
struct Class_0042dc21 {
    bool operator()(const std::pair<EEComplexUnit *, S32> &a, const std::pair<EEComplexUnit *, S32> &b) const;
};

class EEAIFOBestRegionToAttack {
public:
    EEAIFOBestRegionToAttack(EECPAttackSubGroup *group, const U2DPoint<S32> &from);     // ee:0042dc67
    virtual ~EEAIFOBestRegionToAttack() {}
    virtual float FUN_0042dd02(const EECPILocation &place) = 0;     // the more the better

    U2DPoint<S32> mFrom;                // 4
    EECPAttackSubGroup *mGroup;         // c
};

class EEAIFOBestInfluenceRegionToAttack : public EEAIFOBestRegionToAttack {
public:
    EEAIFOBestInfluenceRegionToAttack(EECPAttackSubGroup *group, const U2DPoint<S32> &from);    // ee:0042dc90
    virtual float FUN_0042dd02(const EECPILocation &place);
};

ASSERT_SIZE(EEAIFOBestInfluenceRegionToAttack, 0x10);

class EEAIFOBestInfluenceRegionToAirStrike : public EEAIFOBestRegionToAttack {
public:
    EEAIFOBestInfluenceRegionToAirStrike(EECPAttackSubGroup *group, const U2DPoint<S32> &from, float chance);   // ee:0042dcac
    virtual float FUN_0042dd02(const EECPILocation &place);

    U32 mUnknown10[2];                  // 10   never set
    float mChance;                      // 18   (our name)
    S32 mUnknown1c;                     // 1c   ten times that, at least 1
};

ASSERT_SIZE(EEAIFOBestInfluenceRegionToAirStrike, 0x20);

#endif
