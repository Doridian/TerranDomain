#include "EEAIFOBestRegionToAttack.h"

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

float EEAIFOBestInfluenceRegionToAttack::FUN_0042dd02(const EECPILocation &place) { return 0.0f; }
float EEAIFOBestInfluenceRegionToAirStrike::FUN_0042dd02(const EECPILocation &place) { return 0.0f; }
