// Class_00672a14: a campaign: its scenarios, what its author says about it, and its archive, which it reads and makes
// (the class's name isn't known).
#ifndef EE_CLASS_00672A14_H
#define EE_CLASS_00672A14_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class EESMEffect;
class FSArchive;

class Class_00672a14 {
public:
    Class_00672a14();

    const UWideString &FUN_00672f7a() const;        // the members, in their order
    const UWideString &FUN_00672f7e() const;
    const UWideString &FUN_00672f82() const;
    const UWideString &FUN_00672f86() const;
    const UWideString &FUN_00672f8a() const;
    const std::vector<UWideString> &FUN_00672f8e() const;
    const UWideString &FUN_00672f91() const;
    const UWideString &FUN_00672f98() const;

    // Reads the archive. To edit it, all scenarios have to be on the disk, too. If it can't: false, and why
    bool FUN_00672f9f(const UWideString &file, UWideString &error, bool isToEdit);
    // The files that the scenarios need: pictures and sounds, and on demand the scenarios. With the campaign's
    // folder in their names, or without it. False if some are missing, and which
    bool FUN_00673391(std::vector<UWideString> &files, UWideString &missing, bool withScenarios, bool inCampaign);
    bool FUN_00673ec6(UWideString &error);          // writes the archive

    void FUN_00674126(const UWideString &authorEmail);
    void FUN_00674136(const UWideString &authorName);
    void FUN_00674146(const UWideString &backgroundImage);
    void FUN_00674156(const UWideString &description);
    void FUN_00674166(const UWideString &name);
    void FUN_00674176(const std::vector<UWideString> &scenarios);
    void FUN_00674182(const UWideString &directory);
    void FUN_00674192(const UWideString &password);
    void FUN_006741a5(const UWideString &requiredCivilization);

private:
    // copies files under their names in the campaign, and says which it made
    bool FUN_00672aaa(std::vector<UWideString> &files, std::vector<UWideString> &copies);
    bool FUN_00672cf6(const UWideString &file, UWideString &error);         // writes the list of the scenarios
    UWideString FUN_00672e2d(const UWideString &password);                  // makes it readable
    UWideString FUN_00672e9f(const UWideString &password);                  // and unreadable
    UWideString FUN_00672f11();                                             // the list's name
    bool FUN_006735b9(const UWideString &scenario, std::vector<UWideString> &files, UWideString &missing, bool inCampaign);
    // the sound of an effect that shows a text
    bool FUN_00673845(const UWideString &scenario, EESMEffect *effect, std::vector<UWideString> &files,
                      UWideString &missing, bool inCampaign);
    bool FUN_00673ba4(const UWideString &scenario, std::vector<UWideString> &files, UWideString &missing, bool inCampaign);
    bool FUN_00673c6e(UWideString file);            // it's on the disk, not in an archive
    bool FUN_00673ca2(FSArchive *archive, UWideString &error);

    // the names are the tags' in the archive
    std::vector<UWideString> mScenarios;    // 0
    UWideString mAuthorEmail;               // 10
    UWideString mAuthorName;                // 24
    UWideString mBackgroundImage;           // 38
    UWideString mDescription;               // 4c
    UWideString mName;                      // 60
    UWideString mDirectory;                 // 74 the game's data (our name)
    UWideString mPassword;                  // 88
    UWideString mRequiredCivilization;      // 9c
};

ASSERT_SIZE(Class_00672a14, 0xb0);

#endif
