#include "EECPUnitSelectionGroup.h"

EECPUnitSelectionGroup::EECPUnitSelectionGroup()
{
    mPlayer = NULL;
    mEnemy = NULL;
    mEnemyFile = NULL;
    mOwnFile = NULL;
    mStrategy = NULL;
}

EECPUnitSelectionGroup::~EECPUnitSelectionGroup()
{
    delete mStrategy;
}
