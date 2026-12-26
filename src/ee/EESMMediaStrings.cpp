// "Scenario Manager\EESMMediaStrings.cpp" (an assertion's path).
#include "EESMMediaStrings.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "EESoundObject.h"
#include "EmpireEarth.h"

#include <stdio.h>

const S32 kNoneChosen = 20009;      // a string of Language.dll (our name)

// the lines of the original's file in its messages
#define VERIFY_AT(line, condition)                                                                   \
    if (!(condition))                                                                                \
    ESVerify("C:\\sssi development\\Empire Earth\\Scenario Manager\\EESMMediaStrings.cpp", line, #condition)

bool EESMMediaStrings::FUN_005b4fd5(const UWideString &inScenarioName, std::vector<UWideString> &files,
                                    UWideString &missing, bool inCampaign)
{
    UWideString lacks;
    UWideString file;
    bool result = true;

    for (U32 kind = 1; kind < 3; kind++) {
        file = "";
        if (FUN_005b507a(inScenarioName, kind, file, lacks, inCampaign)) {
            if (file != "") {
                file.ToLower();
                files.push_back(file);
            }
        } else {
            result = false;
            missing += lacks;
        }
    }
    return result;
}

bool EESMMediaStrings::FUN_005b507a(const UWideString &inScenarioName, U32 kind, UWideString &file,
                                    UWideString &missing, bool inCampaign)
{
    std::vector<UWideString> theTokens;
    UWideString campaignPath;
    UWideString otherCampaignPath;
    UWideString name;
    UWideString path;
    UWideString otherPath;
    UWideString none;
    UWideString file1;
    UWideString file2;
    UWideString scenario;                       // nothing uses it
    bool result = true;

    switch (kind) {
    case 0:
        name = mMovie;
        path = "Movies\\";
        otherPath = "Movies\\";
        campaignPath = "Movies\\";
        otherCampaignPath = "Movies\\";
        file1 = name + ".bik";
        file2 = name + ".bik";
        path += file1;
        otherPath += file2;
        campaignPath += DAT_00913ab8 + file1;
        otherCampaignPath += DAT_00913ab8 + file2;
        break;
    case 1:
        name = mUnknown50;
        path = "Sounds\\";
        otherPath = "Sounds\\";
        campaignPath = "Sounds\\";
        otherCampaignPath = "Sounds\\";
        file1 = name + ".wav";
        file2 = name + ".mp3";
        path += file1;
        otherPath += file2;
        campaignPath += DAT_00913ab8 + file1;
        otherCampaignPath += DAT_00913ab8 + file2;
        break;
    case 2:
        name = mPicture;
        path = "Scenarios\\";
        otherPath = "Scenarios\\";
        campaignPath = "Scenarios\\";
        otherCampaignPath = "Scenarios\\";
        file1 = name + ".jpg";
        file2 = name + ".jpg";
        path += file1;
        otherPath += file2;
        campaignPath += DAT_00913ab8 + file1;
        otherCampaignPath += DAT_00913ab8 + file2;
        break;
    }
    gResource->GetString(kNoneChosen, none);
    if (name != none && name != "") {
        if (DAT_0091978c->FindFile(path) == 0) {
            file = inCampaign ? campaignPath : path;
        } else if (DAT_0091978c->FindFile(otherPath) == 0) {
            file = inCampaign ? otherCampaignPath : otherPath;
        } else {
            VERIFY_AT(181, inScenarioName.Tokenize("/.\\", theTokens));
            VERIFY_AT(182, theTokens.size() == 3);
            scenario = theTokens[1];
            sprintf(missing, "%s\n", (const char *)file1);
            result = false;
        }
    }
    return result;
}

S32 EESMMediaStrings::FUN_005b5580(FSFileSpec &file)
{
    S32 written = fprintf(file, "{%s}\n", "1_After Math");
    if (written >= 0)
        written = fprintf(file, "%s\n\n", (const char *)mAfterMath);
    if (written >= 0)
        written = fprintf(file, "{%s}\n", "0_Hints");
    if (written >= 0)
        written = fprintf(file, "%s\n\n", (const char *)mHints);
    if (written >= 0)
        written = fprintf(file, "{%s}\n", "3_Instructions");
    if (written >= 0)
        written = fprintf(file, "%s\n\n", (const char *)mInstructions);
    if (written >= 0)
        written = fprintf(file, "{%s}\n", "2_History");
    if (written >= 0)
        written = fprintf(file, "%s\n\n", (const char *)mHistory);
    return written >= 0 ? keseOK : 9;
}

S32 EESMMediaStrings::FUN_005b5650(const UString &name, U32, const UWideString &text)
{
    S32 result;
    if (name == "2_History") {
        mHistory = text; result = keseOK;
    }
    else if (name == "3_Instructions") {
        mInstructions = text; result = keseOK;
    }
    else if (name == "0_Hints") {
        mHints = text; result = keseOK;
    }
    else if (name == "1_After Math") {
        mAfterMath = text; result = keseOK;
    }
    else
        result = 3;
    return result;
}

S32 EESMMediaStrings::FUN_005b56ca(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    result = mAfterMath.Load(*file);
    if (result == keseOK)
        result = mHints.Load(*file);
    if (result == keseOK)
        result = mHistory.Load(*file);
    if (result == keseOK)
        result = mMovie.Load(*file);
    if (result == keseOK)
        result = mUnknown50.Load(*file);
    if (result == keseOK)
        result = mInstructions.Load(*file);
    if (result == keseOK)
        result = mPicture.Load(*file);
    return result;
}

S32 EESMMediaStrings::FUN_005b571e(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    result = mAfterMath.Save(*file);
    if (result == keseOK)
        result = mHints.Save(*file);
    if (result == keseOK)
        result = mHistory.Save(*file);
    if (result == keseOK)
        result = mMovie.Save(*file);
    if (result == keseOK)
        result = mUnknown50.Save(*file);
    if (result == keseOK)
        result = mInstructions.Save(*file);
    if (result == keseOK)
        result = mPicture.Save(*file);
    return result;
}

S32 EESMMediaStrings::FUN_005b5772(const UString &name, U32)
{
    S32 result;

    if (name == "2_History")
        result = keseOK;
    else if (name == "3_Instructions")
        result = keseOK;
    else if (name == "0_Hints")
        result = keseOK;
    else if (name == "1_After Math")
        result = keseOK;
    else
        result = 3;
    return result;
}
