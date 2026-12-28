// EECampaignEditorBehavior: what the campaign editor does. The original's file isn't known.
#define FSARCHIVE_FINDFILE_IMPORTED
#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSArchive.h"
#include "../lle/FSMemoryFile.h"
#include "../lle/FSPath.h"
#include "../lle/UResourceFile.h"

#include <algorithm>
#include <set>

#include "EECampaignEditorBehavior.h"
#include "EECampaignFormManager.h"
#include "EESoundObject.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

// The texts (our names)
const S32 kStringNoScenarios = 0x1bca;
const S32 kStringNoName = 0x1bd0;
const S32 kStringNewCampaign = 0x1bd1;
const S32 kStringNoEmail = 0x1bd2;
const S32 kStringNoAuthor = 0x1bd3;
const S32 kStringNoDescription = 0x1bd4;
const S32 kStringNoDelete = 0x1bd7;
const S32 kStringScenarioChanged = 0x7c67;

const U32 kExtensionLength = 4;                     // with its dot

EECampaignEditorBehavior::EECampaignEditorBehavior() : mIsNew(false), mIsChanged(false)
{
}

EECampaignEditorBehavior::~EECampaignEditorBehavior()
{
}

bool EECampaignEditorBehavior::FUN_00674264(const UWideString &scenario)
{
    std::vector<UWideString> scenarios;
    bool result = false;
    std::vector<UWideString>::iterator at = std::find(mScenarios.begin(), mScenarios.end(), scenario);

    if (at != mScenarios.end()) {
        mScenarios.erase(at);
        scenarios = mCampaign.FUN_00672f8e();
        scenarios.push_back(scenario);
        mCampaign.FUN_00674176(scenarios);
        result = true;
        mIsChanged = true;
    }
    return result;
}

bool EECampaignEditorBehavior::FUN_00674319(const UWideString &scenario, S32 places)
{
    std::vector<UWideString> scenarios;
    UWideString unused;
    S32 place = 0;
    bool isFound = false;
    bool result = false;

    scenarios = mCampaign.FUN_00672f8e();
    std::vector<UWideString>::iterator at = scenarios.begin();
    for (; at != scenarios.end() && !isFound; ++at, place++) {
        if (*at == scenario)
            isFound = true;
    }
    if (isFound) {
        S32 to = place + places - 1;

        if (to >= 0 && to < (S32)scenarios.size()) {
            at = std::find(scenarios.begin(), scenarios.end(), scenario);
            scenarios.erase(at);
            if (to > place)
                to--;
            scenarios.insert(scenarios.begin() + to, scenario);
            mCampaign.FUN_00674176(scenarios);
            result = true;
            mIsChanged = true;
        }
    }
    return result;
}

S32 EECampaignEditorBehavior::FUN_0067446a()
{
    UWideString text;
    std::vector<UWideString> scenarios;

    S32 status = gResource->GetString(kStringNewCampaign, text);
    if (status == keseOK) {
        mCampaign.FUN_00674166(text);
        status = gResource->GetString(kStringNoEmail, text);
        if (status == keseOK) {
            mCampaign.FUN_00674126(text);
            status = gResource->GetString(kStringNoAuthor, text);
            if (status == keseOK) {
                mCampaign.FUN_00674136(text);
                status = gResource->GetString(kStringNoDescription, text);
                if (status == keseOK) {
                    mCampaign.FUN_00674156(text);
                    scenarios = mCampaign.FUN_00672f8e();
                    for (std::vector<UWideString>::iterator at = scenarios.begin(); at != scenarios.end(); ++at)
                        FUN_00674fe3(*at);
                    mPassword = "";
                    mIsChanged = false;
                    mIsNew = true;
                }
            }
        }
    }
    return status;
}

bool EECampaignEditorBehavior::FUN_0067458a(const UWideString &file, UWideString &error)
{
    UWideString name(file);
    FSFileSpec campaign;
    UWideString text;
    bool result = false;

    campaign.SetVolume(gStartupVolume);
    campaign.SetDirectory(gStartupDirectory + "data\\" + "Campaigns\\");
    campaign.SetFile(UString(file));
    if (campaign.Delete() == keseOK) {
        if (name.GetLength() > kExtensionLength)
            name.InsertString("", name.GetLength() - kExtensionLength, true);

        std::vector<UWideString>::iterator at = std::find(mCampaigns.begin(), mCampaigns.end(), name);
        if (at != mCampaigns.end())
            mCampaigns.erase(at);
        mIsChanged = false;
        result = true;
    } else {
        gResource->GetString(kStringNoDelete, text);
        error = text;
    }
    return result;
}

void EECampaignEditorBehavior::FUN_00674711(std::vector<UWideString> &campaigns)
{
    campaigns = mCampaigns;
}

void EECampaignEditorBehavior::FUN_00674724(std::vector<UWideString> &scenarios)
{
    scenarios = mScenarios;
}

bool EECampaignEditorBehavior::FUN_00674737()
{
    UWideString password(mCampaign.FUN_00672f91());
    bool result = false;

    if (mIsNew != false || password == "" || mPassword == password)
        result = true;
    return result;
}

const UWideString &EECampaignEditorBehavior::FUN_0067479a()
{
    return mCampaign.FUN_00672f82();
}

const UWideString &EECampaignEditorBehavior::FUN_006747a2()
{
    return mCampaign.FUN_00672f98();
}

void EECampaignEditorBehavior::FUN_006747aa(std::vector<UWideString> &scenarios)
{
    scenarios = mCampaign.FUN_00672f8e();
}

UWideString EECampaignEditorBehavior::FUN_006747bf()
{
    return mCampaign.FUN_00672f7a();
}

UWideString EECampaignEditorBehavior::FUN_006747d9()
{
    return mCampaign.FUN_00672f7e();
}

UWideString EECampaignEditorBehavior::FUN_006747f3()
{
    return mCampaign.FUN_00672f86();
}

UWideString EECampaignEditorBehavior::FUN_0067480d()
{
    return mCampaign.FUN_00672f8a();
}

bool EECampaignEditorBehavior::FUN_00674827(std::vector<UWideString> &files, UWideString &missing)
{
    return mCampaign.FUN_00673391(files, missing, false, false);
}

bool EECampaignEditorBehavior::FUN_0067483e()
{
    std::set<UString> files;
    std::set<UString>::iterator at;
    UWideString name;
    UWideString extension;
    UWideString message;
    UWideString format;
    UString pattern;
    FSFileSpec directory;
    FSMemoryFile *scenario = NULL;
    FSFileSpec *campaign = NULL;
    FSArchive *archive = NULL;
    FSPath *campaigns = new FSPath;
    FSPath *scenarios = new FSPath;
    bool isShown = false;

    mCampaign.FUN_00674182(UWideString(gStartupDirectory + "data\\"));

    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Campaigns\\");
    campaigns->AddDirectory(directory, true);
    pattern = UString("*") + DAT_009196f8;
    campaigns->ListFiles(pattern, files);
    mCampaigns.clear();
    for (at = files.begin(); at != files.end(); ++at) {
        name = *at;
        if (name.GetLength() > kExtensionLength) {
            extension = name.GetIndexedSubstring(name.GetLength() - kExtensionLength, name.GetLength() - 1);
            extension.ToLower();
            if (extension == DAT_009196f8)
                name = name.GetIndexedSubstring(0, name.GetLength() - kExtensionLength - 1);
        }
        if (!(EECampaignFormManager::FUN_00675bfd(name) > 0))
            mCampaigns.push_back(name);
    }

    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
    scenarios->AddDirectory(directory, true);
    pattern = UString("*") + DAT_00919718;
    scenarios->ListFiles(pattern, files);
    mScenarios.clear();
    for (at = files.begin(); at != files.end(); ++at) {
        name = *at;
        if (name.GetLength() > kExtensionLength) {
            extension = name.GetIndexedSubstring(name.GetLength() - kExtensionLength, name.GetLength() - 1);
            extension.ToLower();
            if (extension == DAT_00919718)
                name = name.GetIndexedSubstring(0, name.GetLength() - kExtensionLength - 1);
        }
        if (std::find(mCampaign.FUN_00672f8e().begin(), mCampaign.FUN_00672f8e().end(), name) == mCampaign.FUN_00672f8e().end()) {
            mScenarios.push_back(name);
            std::sort(mScenarios.begin(), mScenarios.end());
        } else {
            // the campaign has it: is it still the same?
            U32 checksum = 0;

            S32 status = campaigns->FindFile(UString(FUN_0067480d() + DAT_009196f8), campaign);
            if (status == keseOK) {
                archive = new FSArchive(*campaign);
                if (archive->Open() == keseOK) {
                    status = archive->FindFile("Scenarios\\" + DAT_00913ab8 + name + DAT_00919718, scenario);
                    if (status == keseOK) {
                        U32 length;

                        if (scenario->Open(kfsaRead) == keseOK && scenario->GetLength(length) == keseOK) {
                            for (U32 i = 0; i < length; i++) {
                                unsigned char byte;

                                scenario->Read(byte);
                                checksum += byte;
                            }
                            if (!isShown && checksum != FUN_00534814(directory, UString(name + DAT_00919718), false)) {
                                gResource->GetString(kStringScenarioChanged, format);
                                sprintf(message, format, (const char *)FUN_0067480d(), (const char *)name);
                                gUIManager->FUN_0065c6a9(message, 1, 0, NULL, true);
                                isShown = true;
                            }
                        }
                        scenario->Close();
                        delete scenario;
                        scenario = NULL;
                    }
                }
                archive->Close();
                delete archive;
                archive = NULL;
            }
        }
    }
    campaigns->Dereference();
    scenarios->Dereference();
    delete campaign;
    delete archive;
    return true;
}

bool EECampaignEditorBehavior::FUN_00674fe3(const UWideString &scenario)
{
    std::vector<UWideString> scenarios;
    bool result = false;

    scenarios = mCampaign.FUN_00672f8e();

    std::vector<UWideString>::iterator at = std::find(scenarios.begin(), scenarios.end(), scenario);
    if (at != scenarios.end()) {
        scenarios.erase(at);
        mCampaign.FUN_00674176(scenarios);
        mScenarios.push_back(scenario);
        std::sort(mScenarios.begin(), mScenarios.end());
        result = true;
        mIsChanged = true;
    }
    return result;
}

bool EECampaignEditorBehavior::FUN_006750c4(UWideString &error)
{
    bool result = FUN_0067525a(error);

    if (result) {
        mCampaign.FUN_00674192(mPassword);
        result = mCampaign.FUN_00673ec6(error);
        if (result) {
            result = FUN_0067483e();
            mIsChanged = false;
        }
    }
    return result;
}

bool EECampaignEditorBehavior::FUN_00675108(const UWideString &file, UWideString &error)
{
    UWideString path;

    path = "Campaigns\\";
    path += file;

    bool result = mCampaign.FUN_00672f9f(path, error, true);
    if (result) {
        result = FUN_0067483e();
        mIsChanged = false;
        mIsNew = false;
        mPassword = "";
    }
    return result;
}

void EECampaignEditorBehavior::FUN_00675185(const UWideString &authorEmail)
{
    mCampaign.FUN_00674126(authorEmail);
}

void EECampaignEditorBehavior::FUN_00675194(const UWideString &authorName)
{
    mCampaign.FUN_00674136(authorName);
}

void EECampaignEditorBehavior::FUN_006751a3(const UWideString &backgroundImage)
{
    mCampaign.FUN_00674146(backgroundImage);
}

void EECampaignEditorBehavior::FUN_006751b2(const UWideString &description)
{
    mCampaign.FUN_00674156(description);
}

void EECampaignEditorBehavior::FUN_006751c1(const UWideString &name)
{
    mCampaign.FUN_00674166(name);
}

void EECampaignEditorBehavior::FUN_006751d0(const UWideString &password)
{
    mPassword = password;
    mIsChanged = true;
}

void EECampaignEditorBehavior::FUN_006751ee(const UWideString &requiredCivilization)
{
    mCampaign.FUN_006741a5(requiredCivilization);
}

bool EECampaignEditorBehavior::FUN_006751fd(UWideString &)
{
    return true;
}

bool EECampaignEditorBehavior::FUN_00675202(UWideString &error)
{
    UWideString name(mCampaign.FUN_00672f8a());
    bool result = false;

    if (name != "")
        result = true;
    else
        gResource->GetString(kStringNoName, error);
    return result;
}

bool EECampaignEditorBehavior::FUN_0067525a(UWideString &error)
{
    bool result = false;

    if (FUN_00675202(error) && FUN_006751fd(error) && FUN_00675291(error))
        result = true;
    return result;
}

bool EECampaignEditorBehavior::FUN_00675291(UWideString &error)
{
    std::vector<UWideString> scenarios;
    bool result = false;

    scenarios = mCampaign.FUN_00672f8e();
    if (scenarios.size() > 0)
        result = true;
    else
        gResource->GetString(kStringNoScenarios, error);
    return result;
}
