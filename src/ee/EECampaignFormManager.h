// EECampaignFormManager: what the form that a campaign's scenario is chosen in knows (from RTTI).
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
    static U32 FUN_00675bfd(const UWideString &campaign);   // the checksum that a campaign of the game's has to have, or 0
    void FUN_00675ca2();                                    // the archive's checksum

    // our names
    U32 GetChecksum() const { return mChecksum; }
    const UWideString &GetCampaignName() const { return mCampaignName; }
    void SetCampaignName(const UWideString &name) { mCampaignName = name; }
    void SetDescription(const UWideString &description) { mDescription = description; }
    void SetRequiredCivilization(const UWideString &civilization) { mRequiredCivilization = civilization; }

    Class_00672a14 mCampaign;                               // 4  the one whose archive was read last
    UWideString mDescription;                               // b4
    UWideString mCampaignName;                              // c8 its archive's, without the extension. For the next
    UWideString mScenarioName;                              // dc     game's options: these four
    UWideString mRequiredCivilization;                      // f0
    U32 mDifficultyLevel;                                   // 104
    U32 mChecksum;                                          // 108
    bool mIsLearning;                                       // 10c the learning campaign
};

ASSERT_SIZE(EECampaignFormManager, 0x110);

#endif
