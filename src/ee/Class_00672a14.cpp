// Class_00672a14: a campaign and its archive. The original's file isn't known.
#define FSARCHIVE_FINDFILE_IMPORTED
#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSArchive.h"
#include "../lle/FSPath.h"
#include "../lle/UEncryption.h"
#include "../lle/UResourceFile.h"

#include <algorithm>

#include "Class_00672a14.h"
#include "Class_0053db01.h"
#include "EEPSaveGameHeader.h"
#include "EEPTRestorable.h"
#include "EEScenarioManager.h"
#include "EESMEffect.h"
#include "EESMMediaStrings.h"
#include "EESoundObject.h"
#include "EmpireEarth.h"

// The texts (our names)
const S32 kStringNoWrite = 0x1bcb;
const S32 kStringNoName = 0x1bd0;
const S32 kStringNoCreate = 0x1bd5;
const S32 kStringMissingFiles = 0x1bd6;
const S32 kStringNoOpen = 0x1bf0;
const S32 kStringNoScenario = 0x1bfb;
const S32 kStringNoTag = 0x1bfc;
const S32 kStringNoPicture = 0x4e29;
const S32 kStringScenarioChanged = 0x7c67;

const S32 kTagScenarioManager = 6;                  // of the parts of a scenario's file
const U32 kExtensionLength = 4;                     // with its dot

// The archive's tags
static UWideString DAT_00943648("AuthorName");
static UWideString DAT_00943630("AuthorEmail");
static UWideString DAT_00943618("CampaignName");
static UWideString DAT_00943600("CampaignDescription");
static UWideString DAT_009435e8("CampaignPassword");
static UWideString DAT_009435d0("RequiredCivName");
static UWideString DAT_009435b8("BackgroundImage");
static UWideString DAT_009435a0("ScenarioList.txt"); // and the file with the scenarios' names


Class_00672a14::Class_00672a14()
{
    mDirectory = gStartupDirectory + "data\\";
    mRequiredCivilization = "";
    mBackgroundImage = "";
}

bool Class_00672a14::FUN_00672aaa(std::vector<UWideString> &files, std::vector<UWideString> &copies)
{
    std::vector<UWideString> unused;
    std::vector<UWideString> names;
    UWideString missing;
    UString target;
    UString path;
    UString lowerPath;
    UString lowerFile;
    bool result = false;
    FSFileSpec *file;

    if (FUN_00673391(copies, missing, true, true)) {
        std::vector<UWideString>::iterator from = files.begin();
        for (std::vector<UWideString>::iterator to = copies.begin(); to != copies.end(); ++to, ++from) {
            S32 status = DAT_0091978c->FindFile((const char *)*from, file);
            if (status != keseOK)
                break;
            path = file->GetVolume() + file->GetDirectory() + file->GetFile();
            lowerPath = path;
            lowerPath.ToLower();
            lowerFile = *from;
            lowerFile.ToLower();
            target = path.GetSubstring(0, lowerPath.Find(lowerFile)) + *to;
            if (file->Copy(target, false, false) != keseOK)
                break;
            names.push_back(*to);
            delete file;
        }
        if (names.size() == copies.size())
            result = true;
    }
    return result;
}

bool Class_00672a14::FUN_00672cf6(const UWideString &name, UWideString &error)
{
    FSFileSpec file;
    UString fileName;
    UString line;
    const std::vector<UWideString> &scenarios = mScenarios;
    bool result = false;

    file.SetVolume(gStartupVolume);
    file.SetDirectory(UString(mDirectory));
    fileName = name;
    file.SetFile(fileName);
    file.Delete();

    S32 status = file.Create();
    if (status == keseOK)
        status = file.Open(kfsaWrite);
    if (status == keseOK) {
        for (std::vector<UWideString>::const_iterator at = scenarios.begin(); at != scenarios.end() && status == keseOK; ++at) {
            line = *at;
            line += DAT_00919718;
            status = line.Save(file);
        }
        if (status != keseOK)
            gResource->GetString(kStringNoWrite, error);
    } else
        gResource->GetString(kStringNoCreate, error);
    if (status == keseOK && file.Close() == keseOK)
        result = true;
    return result;
}

UWideString Class_00672a14::FUN_00672e2d(const UWideString &password)
{
    UWideString result;
    UString plain;
    UString encrypted(password);

    UEDecryptUString(encrypted, plain);
    result = plain;
    return result;
}

UWideString Class_00672a14::FUN_00672e9f(const UWideString &password)
{
    UWideString result;
    UString encrypted;
    UString plain(password);

    UEEncryptUString(plain, encrypted);
    result = encrypted;
    return result;
}

UWideString Class_00672a14::FUN_00672f11()
{
    UWideString file;

    file = UWideString("Campaigns\\");
    file += DAT_00913ab8;
    file += DAT_009435a0;
    return file;
}

const UWideString &Class_00672a14::FUN_00672f7a() const
{
    return mAuthorEmail;
}

const UWideString &Class_00672a14::FUN_00672f7e() const
{
    return mAuthorName;
}

const UWideString &Class_00672a14::FUN_00672f82() const
{
    return mBackgroundImage;
}

const UWideString &Class_00672a14::FUN_00672f86() const
{
    return mDescription;
}

const UWideString &Class_00672a14::FUN_00672f8a() const
{
    return mName;
}

const std::vector<UWideString> &Class_00672a14::FUN_00672f8e() const
{
    return mScenarios;
}

const UWideString &Class_00672a14::FUN_00672f91() const
{
    return mPassword;
}

const UWideString &Class_00672a14::FUN_00672f98() const
{
    return mRequiredCivilization;
}

bool Class_00672a14::FUN_00672f9f(const UWideString &name, UWideString &error, bool isToEdit)
{
    UWideString text;
    UWideString password;
    UWideString scenario;
    UWideString listName;
    UWideString civilization;
    UString line;
    FSFileSpec *file = NULL;
    FSMemoryFile *list = NULL;
    bool result = false;

    S32 status = DAT_0091978c->FindFile(UString(name), file);
    if (status == keseOK) {
        FSArchive *archive = new FSArchive(*file);

        if (archive->Open() == keseOK) {
            archive->GetTag(DAT_009435d0, civilization);
            if (civilization == " ")
                mRequiredCivilization = "";
            else
                mRequiredCivilization = civilization;
            archive->GetTag(DAT_009435b8, mBackgroundImage);
            if (archive->GetTag(DAT_00943618, mName) == keseOK && archive->GetTag(DAT_00943600, mDescription) == keseOK
                && archive->GetTag(DAT_00943648, mAuthorName) == keseOK
                && archive->GetTag(DAT_00943630, mAuthorEmail) == keseOK) {
                archive->GetTag(DAT_009435e8, password);
                if (password != "")
                    mPassword = FUN_00672e2d(password);
                else
                    mPassword = "";
                listName = FUN_00672f11();
                if (archive->FindFile(listName, list) == keseOK) {
                    mScenarios.clear();
                    result = true;
                    while (line.Load(*list) == keseOK) {
                        scenario = line;
                        if (isToEdit) {
                            bool isThere = DAT_0091978c->FindFile("Scenarios\\" + scenario) == keseOK;

                            if (isThere) {
                                if (scenario.GetLength() > kExtensionLength)
                                    scenario.InsertString("", scenario.GetLength() - kExtensionLength, true);
                                mScenarios.insert(mScenarios.end(), scenario);
                            } else {
                                gResource->GetString(kStringNoScenario, text);
                                sprintf(error, text, (const char *)scenario);
                                mScenarios.clear();
                                result = false;
                                break;
                            }
                        } else {
                            if (scenario.GetLength() > kExtensionLength)
                                scenario.InsertString("", scenario.GetLength() - kExtensionLength, true);
                            mScenarios.insert(mScenarios.end(), scenario);
                        }
                    }
                    delete list;
                } else
                    gResource->GetString(kStringNoTag, error);
            } else
                gResource->GetString(kStringNoTag, error);
        } else
            gResource->GetString(kStringNoOpen, error);
        delete archive;
        delete file;
    } else
        gResource->GetString(kStringNoOpen, error);
    return result;
}

bool Class_00672a14::FUN_00673391(std::vector<UWideString> &files, UWideString &missing, bool withScenarios, bool inCampaign)
{
    UWideString noPicture;
    EEPSaveGameHeader header;                       // nothing uses it, nor the texts and two of the names
    EESMMediaStrings media;
    UWideString scenario;
    UWideString unused;
    UWideString unused2;
    UWideString campaignScenario;
    UWideString folder;
    bool result = true;

    const std::vector<UWideString> &scenarios = mScenarios;
    for (std::vector<UWideString>::const_iterator at = scenarios.begin(); at != scenarios.end(); ++at) {
        scenario = "";
        scenario += "Scenarios\\";
        scenario += *at;
        scenario += DAT_00919718;
        campaignScenario = "";
        campaignScenario += "Scenarios\\";
        campaignScenario += DAT_00913ab8;
        campaignScenario += *at;
        campaignScenario += DAT_00919718;
        if (withScenarios)
            files.push_back(inCampaign ? campaignScenario : scenario);
        if (!FUN_006735b9(scenario, files, missing, inCampaign)) {
            result = false;
            break;
        }
    }
    gResource->GetString(kStringNoPicture, noPicture);
    if (mBackgroundImage.GetLength() > 0 && !mBackgroundImage.Equals(noPicture)) {
        folder = inCampaign ? DAT_00913ab8 : UWideString("");

        files.push_back("Scenarios\\" + folder + mBackgroundImage);
    }
    return result;
}

bool Class_00672a14::FUN_006735b9(const UWideString &scenario, std::vector<UWideString> &files, UWideString &missing,
                                  bool inCampaign)
{
    EEPSaveGameHeader header;
    EESMMediaStrings media;
    std::vector<UWideString> found;
    UWideString name;
    UWideString text;
    UWideString lacks;
    bool result = false;
    bool isMissing = false;
    std::vector<UWideString>::iterator at;
    FSFileSpec *file;

    S32 status = DAT_0091978c->FindFile(UString(scenario), file);
    if (status == keseOK) {
        if (header.FUN_0053f60a(file) == keseOK) {
            media = header.mMedia;
            if (media.FUN_005b4fd5(scenario, found, lacks, inCampaign)) {
                for (at = found.begin(); at != found.end(); ++at) {
                    if (FUN_00673c6e(*at)) {
                        name = *at;
                        name.ToLower();
                        std::vector<UWideString>::iterator known = std::find(files.begin(), files.end(), name);
                        if (known == files.end())
                            files.push_back(name);
                    }
                }
                result = true;
            } else
                isMissing = true;
            if (!FUN_00673ba4(scenario, files, lacks, inCampaign)) {
                result = false;
                isMissing = true;
            }
        } else {
            result = false;
            isMissing = false;
        }
        delete file;
        file = NULL;
    }
    if (!result) {
        if (isMissing) {
            gResource->GetString(kStringMissingFiles, text);
            sprintf(missing, text, (const char *)scenario);
            missing += "\n\n" + lacks;
        } else {
            gResource->GetString(kStringScenarioChanged, text);
            sprintf(missing, text, (const char *)mName, (const char *)scenario);
        }
    }
    return result;
}

bool Class_00672a14::FUN_00673845(const UWideString &, EESMEffect *effect, std::vector<UWideString> &files,
                                  UWideString &missing, bool inCampaign)
{
    UWideString path;
    UWideString sound;
    UString whole;
    UString after;
    UString before;
    UString base;
    bool result = true;

    if (effect->mKind == 4 && (effect->mTextAction == 0 || effect->mTextAction == 2)) {
        sound = effect->mSound;
        if (sound != "") {
            base = "Sounds\\";
            base += sound;
            path = "";
            if (base.GetLength() > kExtensionLength
                && (base.GetSubstring(base.GetLength() - kExtensionLength, kExtensionLength).EqualsIgnoreCase(".wav", kExtensionLength)
                    || base.GetSubstring(base.GetLength() - kExtensionLength, kExtensionLength).EqualsIgnoreCase(".mp3", kExtensionLength))) {
                path = base;
                if (DAT_0091978c->FindFile(path) != keseOK)
                    path = "";
            } else {
                path = base + ".wav";
                if (DAT_0091978c->FindFile(path) != keseOK) {
                    path = base + ".mp3";
                    if (DAT_0091978c->FindFile(path) != keseOK)
                        path = "";
                }
            }
            if (path != "") {
                if (FUN_00673c6e(path)) {
                    if (inCampaign) {
                        whole = path;

                        U32 at = whole.Find(sound);
                        if (at != whole.GetLength()) {
                            before = whole.GetSubstring(0, at);
                            after = whole.GetSubstring(at, whole.GetLength());
                            path = before + (const char *)DAT_00913ab8 + after;
                        }
                    }
                    std::vector<UWideString>::iterator known = std::find(files.begin(), files.end(), path);
                    if (known == files.end())
                        files.push_back(UWideString(path));
                }
            } else {
                sprintf(missing, "%s\n", (const char *)base);
                result = false;
            }
        }
    }
    return result;
}

bool Class_00672a14::FUN_00673ba4(const UWideString &scenario, std::vector<UWideString> &files, UWideString &missing,
                                  bool inCampaign)
{
    UWideString lacks;
    EEScenarioManager *manager = NULL;
    FSPersistent *persistent = NULL;
    bool result = false;

    S32 status = FUN_0053e117(UString(scenario), kTagScenarioManager, persistent);
    if (status == keseOK) {
        EEPTPRestorable<EEScenarioManager> *part = dynamic_cast<EEPTPRestorable<EEScenarioManager> *>(persistent);

        if (part != NULL)
            manager = part->mObject;
        if (manager != NULL) {
            result = true;
            for (std::vector<EESMEffect *>::iterator at = manager->mEffects.begin(); at != manager->mEffects.end(); ++at) {
                if (!FUN_00673845(scenario, *at, files, lacks, inCampaign)) {
                    result = false;
                    missing += lacks;
                }
            }
            delete manager;
        }
    }
    return result;
}

bool Class_00672a14::FUN_00673c6e(UWideString file)
{
    bool isInArchive = false;

    DAT_0091978c->GetFileArchiveStatus(file, isInArchive);
    return !isInArchive;
}

bool Class_00672a14::FUN_00673ca2(FSArchive *archive, UWideString &error)
{
    std::vector<UWideString> files;
    std::vector<UWideString> copies;
    std::vector<UString> names;
    UWideString listName;
    FSFileSpec directory;
    UString name;
    bool result = false;
    FSFileSpec *file;

    if (FUN_00673391(files, error, true, false)) {
        listName = FUN_00672f11();
        if (FUN_00672cf6(listName, error)) {
            std::vector<UWideString>::iterator at;

            if (FUN_00672aaa(files, copies)) {
                for (at = copies.begin(); at != copies.end(); ++at) {
                    name = "";
                    name += *at;
                    names.push_back(name);
                }
                names.push_back((const char *)listName);
                directory.SetDirectory((const char *)mDirectory);
                if (archive->Create(directory, names, 0x1000) == keseOK)
                    result = true;
                else
                    gResource->GetString(kStringNoWrite, error);
            }
            if (listName.GetLength() > 0)
                copies.push_back((const char *)listName);
            for (at = copies.begin(); at != copies.end(); ++at) {
                S32 status = DAT_0091978c->FindFile((const char *)*at, file);

                if (status == keseOK) {
                    file->Delete();
                    delete file;
                }
            }
        }
    }
    return result;
}

bool Class_00672a14::FUN_00673ec6(UWideString &error)
{
    FSFileSpec file;
    UWideString password;
    UWideString civilization;
    UString path;
    UString unused;
    bool result = false;

    if (mName != "") {
        file.SetVolume(gStartupVolume);
        file.SetDirectory(UString(mDirectory));
        path += "Campaigns\\";
        path += UString(FUN_00672f8a());
        path += DAT_009196f8;
        file.SetFile(path);

        FSArchive *archive = new FSArchive(file);

        if (mRequiredCivilization.GetLength() > 0)
            civilization = mRequiredCivilization;
        else
            civilization = " ";
        if (archive->SetTag(DAT_009435d0, civilization) == keseOK && archive->SetTag(DAT_009435b8, mBackgroundImage) == keseOK
            && archive->SetTag(DAT_00943618, mName) == keseOK && archive->SetTag(DAT_00943600, mDescription) == keseOK
            && archive->SetTag(DAT_00943648, mAuthorName) == keseOK
            && archive->SetTag(DAT_00943630, mAuthorEmail) == keseOK) {
            S32 status = keseOK;

            if (mPassword != "") {
                password = FUN_00672e9f(mPassword);
                status = archive->SetTag(DAT_009435e8, password);
            }
            if (status == keseOK)
                result = FUN_00673ca2(archive, error);
        }
        delete archive;
    } else
        gResource->GetString(kStringNoName, error);
    return result;
}

void Class_00672a14::FUN_00674126(const UWideString &authorEmail)
{
    mAuthorEmail = authorEmail;
}

void Class_00672a14::FUN_00674136(const UWideString &authorName)
{
    mAuthorName = authorName;
}

void Class_00672a14::FUN_00674146(const UWideString &backgroundImage)
{
    mBackgroundImage = backgroundImage;
}

void Class_00672a14::FUN_00674156(const UWideString &description)
{
    mDescription = description;
}

void Class_00672a14::FUN_00674166(const UWideString &name)
{
    mName = name;
}

void Class_00672a14::FUN_00674176(const std::vector<UWideString> &scenarios)
{
    mScenarios = scenarios;
}

void Class_00672a14::FUN_00674182(const UWideString &directory)
{
    mDirectory = directory;
}

void Class_00672a14::FUN_00674192(const UWideString &password)
{
    mPassword = password;
}

void Class_00672a14::FUN_006741a5(const UWideString &requiredCivilization)
{
    mRequiredCivilization = requiredCivilization;
}
