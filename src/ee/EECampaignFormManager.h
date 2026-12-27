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
    static U32 FUN_00675bfd(const UWideString &name);       // which scenario of a campaign of the game is chosen first

    void FUN_00675ca2();                                    // the number of the campaign's archive, mUnknown108

    Class_00672a14 *GetCampaign() { return &mCampaign; }
    void SetTitle(const UWideString &title) { mTitle = title; }
    void SetUnknownc8(const UWideString &name) { mUnknownc8 = name; }
    void SetUnknownf0(const UWideString &description) { mUnknownf0 = description; }
    U32 GetUnknown108() const { return mUnknown108; }

    Class_00672a14 mCampaign;                               // 4  the one whose archive was read last (our name)
    UWideString mTitle;                                     // b4 (our name)
    UWideString mUnknownc8;                                 // c8 for the next game's options: these four
    UWideString mUnknowndc;                                 // dc
    UWideString mUnknownf0;                                 // f0
    U32 mDifficultyLevel;                                   // 104 (our name)
    U32 mUnknown108;                                        // 108 the archive's number, to tell it from another with its name; 0 without one
    bool mUnknown10c;                                       // 10c
};

ASSERT_SIZE(EECampaignFormManager, 0x110);

#endif
