// UIEntityGroup: controls and hot keys of a form that can be switched off
// together (lle's exports). They aren't its own: the form deletes them.
#ifndef LLE_UIENTITYGROUP_H
#define LLE_UIENTITYGROUP_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

#include <vector>

class UIEntity;

class LLE_API UIEntityGroup {
public:
    UIEntityGroup() { mIsDisabled = 1; }
    ~UIEntityGroup() {}

    // hides the controls, and redraws what was behind them
    void Disable();
    // the controls aren't shown by it, only drawn again if they are
    void Enable();
    UIEntity *GetEntity(U32 index) { return mEntities[index]; }
    U32 GetEntityCount() { return mEntities.size(); }
    bool GetIsEnabled() { return mIsDisabled == 0; }

private:
    friend class UIForm;

    S32 AddEntity(UIEntity *entity)
    {
        mEntities.push_back(entity);
        return 0;
    }
    S32 RemoveEntity(UIEntity *entity);

    std::vector<UIEntity *> mEntities;
    U32 mIsDisabled;
};

ASSERT_SIZE(UIEntityGroup, 0x14);

#endif
