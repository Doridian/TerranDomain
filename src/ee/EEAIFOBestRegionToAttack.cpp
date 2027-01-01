#include "EEAIFOBestRegionToAttack.h"

#include "EEComplexUnit.h"
#include "EEUnitClass.h"
#include "../common/Fixes.h"
#ifdef PORT
#include "EECPILocation.h"
#endif

bool Class_0042dc21::operator()(const std::pair<EEComplexUnit *, S32> &a,
                                const std::pair<EEComplexUnit *, S32> &b) const
{
    S32 type = a.first->mClass->mClassType;
    S32 other = b.first->mClass->mClassType;
    if (other != kClassBuilding19) {
        if (type != kClassBuilding19 && !(a.second > b.second))
            return false;
    } else if (type == kClassBuilding19 && !(b.second > a.second))
        return false;
    return true;
}

EEAIFOBestRegionToAttack::EEAIFOBestRegionToAttack(EECPAttackSubGroup *group, const U2DPoint<S32> &from)
{
    mGroup = group;
    mFrom = from;
}

EEAIFOBestInfluenceRegionToAttack::EEAIFOBestInfluenceRegionToAttack(EECPAttackSubGroup *group,
                                                                     const U2DPoint<S32> &from)
    : EEAIFOBestRegionToAttack(group, from)
{
}

EEAIFOBestInfluenceRegionToAirStrike::EEAIFOBestInfluenceRegionToAirStrike(EECPAttackSubGroup *group,
                                                                           const U2DPoint<S32> &from, float chance)
    : EEAIFOBestRegionToAttack(group, from)
{
    mChance = 0.0f;
    mUnknown1c = 1;
    if (chance > 0.0f) {
        mUnknown1c = (S32)(chance * 10.0f);
        if (mUnknown1c == 0)
            mUnknown1c = 1;
        mChance = chance;
    }
}

// The original says 0 for each
#ifdef PORT
#define VALUE_OF(place) (IsFixed(kFixGroupsAttackNearby) ? -(float)(place).mTile.DistanceToSquared(mFrom) : 0.0f)
#else
#define VALUE_OF(place) 0.0f
#endif

KEPT EEAIFOBestInfluenceRegionToAttack::FUN_0042dd02(const EECPILocation &place) { return VALUE_OF(place); }
KEPT EEAIFOBestInfluenceRegionToAirStrike::FUN_0042dd02(const EECPILocation &place) { return VALUE_OF(place); }
