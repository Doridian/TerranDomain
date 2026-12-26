// EEAIGPModifierEnemyAvoidance: has a search for a way keep clear of a player's
// enemies. Its name is from RTTI; it isn't decompiled yet, nor is its base,
// EEAIGPGModiferUseInfluenceCostsBase, which is one of these.
#ifndef EE_EEAIGPMODIFIERENEMYAVOIDANCE_H
#define EE_EEAIGPMODIFIERENEMYAVOIDANCE_H

#include "../common/StaticAssert.h"
#include "EEAIGraphPathGoalModifierBase.h"

class EEAIGPModifierEnemyAvoidance : public EEAIGraphPathGoalModifierBase {
public:
    EEAIGPModifierEnemyAvoidance(U32 player);

private:
    unsigned char mUnknownc[0x44];
};

ASSERT_SIZE(EEAIGPModifierEnemyAvoidance, 0x50);

#endif
