// EECampaignFormManager: what the form that a campaign's scenario is chosen in knows (from RTTI). It isn't decompiled
// yet: this is only what starting one needs of it.
#ifndef EE_EECAMPAIGNFORMMANAGER_H
#define EE_EECAMPAIGNFORMMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIFormManager.h"
#include "../lle/UWideString.h"
#include "Class_00672a14.h"

class EECampaignFormManager : public UIFormManager {
public:
    EECampaignFormManager();                                // 00675ad0
    virtual ~EECampaignFormManager();                       // 00675b71

    static EECampaignFormManager *FUN_00675bb3();           // the form's, made when it's first needed

    Class_00672a14 mCampaign;                               // 4  the one whose archive was read last (our name)
    UWideString mTitle;                                     // b4 (our name)
    UWideString mUnknownc8;                                 // c8 for the next game's options: these four
    UWideString mUnknowndc;                                 // dc
    UWideString mUnknownf0;                                 // f0
    U32 mDifficultyLevel;                                   // 104 (our name)
    U32 mUnknown108;                                        // 108
    bool mUnknown10c;                                       // 10c
};

ASSERT_SIZE(EECampaignFormManager, 0x110);

#endif
