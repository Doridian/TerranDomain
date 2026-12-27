// EECampaignEditorBehavior: the campaign that is edited, and what could be put into it (from RTTI). The form is
// EEUIECampaignEditorEvents.cpp's.
#ifndef EE_EECAMPAIGNEDITORBEHAVIOR_H
#define EE_EECAMPAIGNEDITORBEHAVIOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"
#include "Class_00672a14.h"

#include <vector>

class EECampaignEditorBehavior {
public:
    EECampaignEditorBehavior();                                     // 006741bb
    virtual ~EECampaignEditorBehavior();                            // 0067422f

    bool FUN_00674264(const UWideString &scenario);                 // puts it into the campaign
    bool FUN_00674319(const UWideString &scenario, S32 places);     // moves it
    S32 FUN_0067446a();                                             // a new campaign
    bool FUN_0067458a(const UWideString &file, UWideString &error); // deletes a campaign
    void FUN_00674711(std::vector<UWideString> &campaigns);
    void FUN_00674724(std::vector<UWideString> &scenarios);         // those that aren't in the campaign
    bool FUN_00674737();                                            // the password is right
    const UWideString &FUN_0067479a();                              // of the campaign: the picture,
    const UWideString &FUN_006747a2();                              // the civilization,
    void FUN_006747aa(std::vector<UWideString> &scenarios);         // the scenarios,
    UWideString FUN_006747bf();                                     // the author's address
    UWideString FUN_006747d9();                                     // and name,
    UWideString FUN_006747f3();                                     // the description
    UWideString FUN_0067480d();                                     // and the name
    bool FUN_00674827(std::vector<UWideString> &files, UWideString &missing);
    bool FUN_0067483e();                                            // looks for all campaigns and scenarios
    bool FUN_00674fe3(const UWideString &scenario);                 // takes it out of the campaign
    bool FUN_006750c4(UWideString &error);                          // saves it
    bool FUN_00675108(const UWideString &file, UWideString &error); // loads one
    void FUN_00675185(const UWideString &authorEmail);
    void FUN_00675194(const UWideString &authorName);
    void FUN_006751a3(const UWideString &backgroundImage);
    void FUN_006751b2(const UWideString &description);
    void FUN_006751c1(const UWideString &name);
    void FUN_006751d0(const UWideString &password);
    void FUN_006751ee(const UWideString &requiredCivilization);

    const UWideString &GetPassword() const { return mPassword; }    // (our name)
    bool GetIsNew() const { return mIsNew; }                        // (our name)
    bool GetIsChanged() const { return mIsChanged; }                // (our name)
    void SetIsChanged(bool isChanged) { mIsChanged = isChanged; }   // (our name)

private:
    bool FUN_006751fd(UWideString &error);                          // always true
    bool FUN_00675202(UWideString &error);                          // it has a name
    bool FUN_0067525a(UWideString &error);                          // it can be saved
    bool FUN_00675291(UWideString &error);                          // it has a scenario

    // our names
    Class_00672a14 mCampaign;                   // 4
    std::vector<UWideString> mCampaigns;        // b4 on the disk, without those that the game has
    std::vector<UWideString> mScenarios;        // c4 that aren't in this one
    UWideString mPassword;                      // d4 as typed
    bool mIsNew;                                // e8
    bool mIsChanged;                            // e9
};

ASSERT_SIZE(EECampaignEditorBehavior, 0xec);

#endif
