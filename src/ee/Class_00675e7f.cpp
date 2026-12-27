// Class_00675e7f: what a player has completed of a campaign. The original's file isn't known.
#define FSARCHIVE_FINDFILE_IMPORTED
#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSArchive.h"
#include "../lle/FSPath.h"

#include <algorithm>

#include "CivilizationBuilder.h"
#include "Class_00675e7f.h"
#include "EECBEditableCivilization.h"
#include "EEPlayer.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The archive's tags; those of each scenario have its number behind them
static UWideString DAT_009436c8("Checksum");
static UWideString DAT_009436b0("NumScenariosCompleted");
static UWideString DAT_00943698("NumCivPointsAvailable");
static UWideString DAT_00943680("ScenarioName");

// where the civilizations are in the archive, and in the user's directory
extern UString DAT_00943670;
extern UString DAT_00943660;

Class_00675e7f::Class_00675e7f()
{
    mCivilizations.clear();
    mScenarios.clear();
    mPoints.clear();
    mCount = 0;
}

Class_00675e7f::~Class_00675e7f()
{
}

void Class_00675e7f::FUN_00675ef2(UWideString &result, const UWideString &campaign, const UWideString &scenario,
                                  U32 checksum)
{
    sprintf(result, "%s.%s.%d", (const char *)campaign, (const char *)scenario, checksum);
}

void Class_00675e7f::FUN_00675f19(std::vector<UWideString> &scenarios)
{
    scenarios.clear();
    scenarios.resize(mScenarios.size());
    for (S32 i = mScenarios.size() - 1; i >= 0; i--)
        scenarios[i] = mScenarios[i];
}

S32 Class_00675e7f::FUN_00675f8a(const UWideString &user, const UWideString &campaign, const UWideString &scenario,
                                 U32 checksum)
{
    std::vector<UWideString> scenarios;
    FSFileSpec directory;
    UWideString civilization;
    UWideString number;
    UWideString previous;
    UString target;
    FSPath *path = new FSPath;
    bool isExtracted = false;
    FSFileSpec *file;
    FSFileSpec *extracted;
    FSMemoryFile *stored;

    S32 status = FUN_0067650f(user, campaign, checksum, false);
    if (status == keseOK) {
        sprintf(number, "%d", checksum);
        directory.SetVolume(gStartupVolume);
        directory.SetDirectory(gStartupDirectory + "Users\\" + (const char *)user + "\\");
        path->AddDirectory(directory, true);
        status = path->FindFile(UString(campaign + number + (const char *)DAT_00919708), file);
        if (status == keseOK) {
            FSArchive *archive = new FSArchive(*file);

            status = archive->Open();
            if (status == keseOK) {
                U32 points = 0;

                previous = "";
                FUN_00675f19(scenarios);

                std::vector<UWideString>::iterator known = std::find(scenarios.begin(), scenarios.end(), scenario);
                if (known == scenarios.end())
                    scenarios.push_back(scenario);
                for (S32 i = 0; i < scenarios.size(); i++) {
                    if (i > 0) {
                        previous = scenarios[i - 1];
                        points = mPoints[i - 1];
                    }
                    if (scenarios[i].EqualsIgnoreCase(scenario))
                        break;
                }
                if (previous.GetLength() > 0) {
                    FUN_00675ef2(civilization, campaign, previous, checksum);
                    status = archive->FindFile(DAT_00943660 + "\\" + (const char *)civilization + DAT_00943670, stored);
                    if (status == keseOK) {
                        target = gStartupVolume + gStartupDirectory + "Users\\" + (const char *)user + "\\"
                            + DAT_00943660 + "\\" + (const char *)civilization + DAT_00943670;
                        status = stored->Copy(target, false, true);
                        if (status == keseOK) {
                            isExtracted = true;
                            status = FUN_00668465(UString(civilization), EEWorld::DAT_00918300.GetOwnPlayer());
                            if (status == keseOK && points > 0)
                                EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown468.FUN_00521b3f(points);
                        }
                    }
                }
            }
            archive->Close();
            delete archive;
            delete file;
        } else {
            status = keseOK;
        }
        // ee's mistake: without a civilization, the path stays
        if (isExtracted) {
            if (path->FindFile(DAT_00943660 + "\\" + (const char *)civilization + DAT_00943670, extracted) == keseOK) {
                extracted->Delete();
                delete extracted;
            }
            path->Dereference();
        }
    }
    return status;
}

S32 Class_00675e7f::FUN_0067650f(const UWideString &user, const UWideString &campaign, U32 checksum, bool isExtracting)
{
    std::vector<UWideString> unused;
    FSFileSpec directory;
    UString target;
    UWideString number;
    UWideString civilization;
    UWideString value;
    UWideString tag;
    UWideString pointsValue;
    FSArchive *archive = NULL;
    FSPath *path = new FSPath;
    S32 points;
    FSFileSpec *file;
    FSMemoryFile *stored;

    sprintf(number, "%d", checksum);
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "Users\\" + (const char *)user + "\\");
    path->AddDirectory(directory, true);
    S32 status = path->FindFile(UString(campaign + number + (const char *)DAT_00919708), file);
    if (status == keseOK) {
        archive = new FSArchive(*file);
        status = archive->Open();
        if (status == keseOK) {
            archive->GetTag(DAT_009436b0, value);
            mCount = atoi(value);
            mScenarios.clear();
            for (U32 i = 0; i < mCount; i++) {
                sprintf(tag, "%s%.03d", (const char *)DAT_00943680, i);
                archive->GetTag(tag, value);
                FUN_00675ef2(civilization, campaign, value, checksum);
                sprintf(tag, "%s%.03d", (const char *)DAT_00943698, i);
                if (archive->GetTag(tag, pointsValue) == keseOK)
                    points = atoi(pointsValue);
                else
                    points = 0;
                mScenarios.push_back(value);
                mCivilizations.push_back(civilization);
                mPoints.push_back(points);
                status = archive->FindFile(DAT_00943660 + "\\" + (const char *)civilization + DAT_00943670, stored);
                if (status != keseOK)
                    break;
                if (isExtracting) {
                    target = gStartupVolume + gStartupDirectory + "Users\\" + (const char *)user + "\\" + DAT_00943660
                        + "\\" + (const char *)civilization + DAT_00943670;
                    status = stored->Copy(target, false, true);
                    if (status != keseOK)
                        break;
                }
            }
        }
        archive->Close();
        delete file;
    } else {
        status = keseOK;
    }
    if (status != keseOK) {
        mCivilizations.clear();
        mScenarios.clear();
        mPoints.clear();
        mCount = 0;
    }
    delete archive;
    path->Dereference();
    return status;
}

S32 Class_00675e7f::FUN_006769f7(const UWideString &user, const UWideString &campaign, const UWideString &scenario,
                                 U32 checksum)
{
    std::vector<UString> extracted;
    std::vector<UString> files;
    FSFileSpec archiveFile;
    UWideString number;
    UWideString civilization;
    UWideString value;
    UWideString tag;
    UWideString pointsValue;
    UString name;
    FSPath *path = new FSPath;
    bool isKnown = false;
    FSFileSpec *file;

    FUN_00675ef2(civilization, campaign, scenario, checksum);
    sprintf(number, "%d", checksum);
    archiveFile.SetVolume(gStartupVolume);
    archiveFile.SetDirectory(gStartupDirectory + "Users\\" + (const char *)user + "\\");
    path->AddDirectory(archiveFile, true);

    S32 points = EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown468.FUN_004aab0a();

    std::vector<UWideString>::iterator known = std::find(mScenarios.begin(), mScenarios.end(), scenario);

    if (known != mScenarios.end())
        isKnown = true;
    FUN_0066892f();
    S32 status = FUN_00667ef7(UString(civilization), true);
    if (status == keseOK) {
        if (!isKnown) {
            mCount++;
            mScenarios.push_back(scenario);
            mCivilizations.push_back(civilization);
            mPoints.push_back(points);
        }
        archiveFile.SetFile(UString(campaign + number + (const char *)DAT_00919708));

        FSArchive *archive = new FSArchive(archiveFile);

        sprintf(value, "%d", mCount);
        archive->SetTag(DAT_009436c8, number);
        archive->SetTag(DAT_009436b0, value);
        files.clear();
        extracted.clear();

        for (U32 i = 0; i < mCount; i++) {
            sprintf(tag, "%s%.03d", (const char *)DAT_00943680, i);
            archive->SetTag(tag, mScenarios[i]);
            sprintf(tag, "%s%.03d", (const char *)DAT_00943698, i);
            if (isKnown && mScenarios[i].EqualsIgnoreCase(scenario))
                sprintf(pointsValue, "%d", points);
            else
                sprintf(pointsValue, "%d", mPoints[i]);
            archive->SetTag(tag, pointsValue);
            name = DAT_00943660 + "\\" + (const char *)mCivilizations[i] + DAT_00943670;
            if (path->FindFile(name, file) != keseOK)
                goto CleanUp;
            files.push_back(name);
            extracted.push_back(name);
            delete file;
        }
        status = archive->Create(archiveFile, files, 0x1000);
    CleanUp:
        for (std::vector<UString>::iterator at = extracted.begin(); at != extracted.end(); ++at) {
            if (path->FindFile(*at, file) == keseOK) {
                file->Delete();
                delete file;
            }
        }
        path->Dereference();
        archive->Close();
        delete archive;
    }
    delete DAT_00943518;
    DAT_00943518 = NULL;
    return status;
}

UString DAT_00943670(".civ");
UString DAT_00943660("Civilizations");
