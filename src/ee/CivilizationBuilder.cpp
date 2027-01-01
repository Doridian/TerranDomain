// The civilization builder: a player's civilization, or one of the menu's, is changed, saved and loaded.
//
// A file (.civ) is the name, with its length before it, and the bonuses' numbers, with how many there are; each a U32.
#include "CivilizationBuilder.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/SESoundManager.h"
#include "../lle/UIFileListBox.h"
#include "../lle/UIForm.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EEAResetAllPlayerInfo.h"
#include "EECBEditableCivilization.h"
#include "EECivilizationManager.h"
#include "EEGameOptions.h"
#include "EEMessages.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEServer.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <mbstring.h>
#include <string.h>

// (our names)
const S32 kStringCantDelete = 0x2740;
const S32 kStringCantCreate = 0x2741;
const S32 kStringCantWrite = 0x2742;
const S32 kStringOverwrite = 0x7455;
const S32 kStringDelete = 0x7456;
const S32 kStringCantLoad = 0x7458;
const S32 kStringPointsLeft = 0x7463;
const S32 kStringCustomName = 0x771c;
const S32 kStringRefused = 0x7c63;
const S32 kStringNameTaken = 0x7c65;
const U32 kLongestName = 512;
const S32 kGameIsPaused = 2;                    // EEWorld::FUN_0052f7f6's

FSFileSpec DAT_009434d0;
UString DAT_009434c0("default");
static UString DAT_009434b0("sounds\\button1.wav");
static UString DAT_009434a0("sounds\\button2.wav");

U32 DAT_0094349c;
U32 DAT_00943498;
EECBEditableCivilization *DAT_00943518;         // what is built, or NULL
static bool DAT_0094351c;                       // the game goes on when the form is closed
static bool DAT_0094351d;                       // it is the scenario editor's: its players are made anew after saving
bool DAT_0094351e;
static bool DAT_0094351f;                       // a file was loaded, so there is a name

// defined at the end
extern UString DAT_00943488;
extern UString DAT_00943478;

bool FUN_00667cf0()
{
    return DAT_00943518->FUN_0066535e();
}

void FUN_00667cfb(const UWideString &name)
{
    DAT_00943518->FUN_00665500(name);
}

bool FUN_00667d0b()
{
    return DAT_00943518->FUN_006653fc();
}

S32 FUN_00667d16(bool isAccepted)
{
    if (DAT_0094351c)
        EEWorld::DAT_00918300.FUN_005318c3();
    if (isAccepted && DAT_00943518 != NULL)
        DAT_00943518->FUN_006651d9();
    FUN_006670da();
    return FUN_00667e4d();
}

U32 FUN_00667d48()
{
    return 300000;
}

U32 FUN_00667d4e()
{
    return 240000;
}

U32 FUN_00667d54()
{
    return 270000;
}

UString FUN_00667d5a(bool isWhole)
{
    UString directory;

    if (isWhole)
        directory = gStartupDirectory + "Users\\default\\" + DAT_00943478 + "\\";
    else
        directory = DAT_00943478 + "\\";
    return directory;
}

S32 FUN_00667e05()
{
    S32 result = keseOK;

    DAT_0094349c = gSoundManager->Load(DAT_009434b0, 0, 1);
    DAT_00943498 = gSoundManager->Load(DAT_009434a0, 0, 1);
    if (DAT_0094349c == 0 || DAT_00943498 == 0)
        result = kErrorNotFound;
    return result;
}

S32 FUN_00667e4d()
{
    gSoundManager->Unload(DAT_0094349c);
    gSoundManager->Unload(DAT_00943498);
    return keseOK;
}

UString FUN_00667e74()
{
    UString directory;

    directory = gStartupDirectory + "Users\\" + DAT_009434c0 + "\\Civilizations\\";
    return directory;
}

S32 FUN_00667ef7(const UString &name, bool isAnswered)
{
    S32 result;
    UWideString format;
    UWideString text;
    bool isTaken = false;

    if (!isAnswered) {
        for (U32 i = 0; i < DAT_00913bd8.FUN_0056b36e(); i++) {
            DbPremadeCivRow row = DAT_00913bd8.GetCivilization(i);

            if (name.EqualsIgnoreCase(row.name)) {
                isTaken = true;
                break;
            }
        }
    }
    if (!isTaken) {
        DAT_009434d0.SetVolume(gStartupVolume);
        DAT_009434d0.SetDirectory(FUN_00667e74());
        DAT_009434d0.SetFile(name + ".civ");
        if (DAT_009434d0.Open(kfsaRead) == keseOK && !isAnswered) {
            result = gResource->GetString(kStringOverwrite, text);
            if (result == keseOK) {
#ifdef PORT
                static bool isDone;             // read when this function is long gone

                isDone = false;
#else
                bool isDone = false;
#endif

                gUIManager->FUN_0065c6e5(text, 1, (UPTR)&isDone, FUN_00668089, NULL);
            }
        } else {
            bool isDone = !isAnswered;

            FUN_00668089((UPTR)&isDone);
            result = keseOK;
        }
    } else {
        gResource->GetString(kStringNameTaken, format);
        sprintf(text, format, (const char *)name);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        result = kErrorFailed;
    }
    return result;
}

void FUN_00668089(UPTR isDone)
{
    std::vector<U32> players;
    UWideString name(DAT_00943518->FUN_0066543a());
    UWideString error;
    UString file(DAT_009434d0.GetFile());
    std::vector<unsigned short> bonuses;
    S32 checksum = 0;
    U32 written = 0;
    U32 length = 0;
    bool closes = *(bool *)isDone;
    U32 player;
    S32 result = DAT_009434d0.Close();

    if (result == keseOK) {
        DAT_009434d0.Delete();
        result = DAT_009434d0.Create();
        if (result == keseOK) {
            result = DAT_009434d0.Open(kfsaWrite);
            if (result == keseOK) {
                length = _mbsnbcnt((const unsigned char *)(const char *)name, name.GetLength());
                result = DAT_009434d0.Write(length);
                if (result == keseOK) {
                    for (U32 i = 0; i < length; i++)
                        checksum += name[(int)i];
                    result = DAT_009434d0.Write((const char *)name, length, written);
                    if (result == keseOK) {
                        bonuses = DAT_00943518->FUN_00665394();

                        U32 number = bonuses.size();

                        result = DAT_009434d0.Write(number);
                        checksum += bonuses.size();
                        if (result == keseOK) {
                            for (std::vector<unsigned short>::iterator bonus = bonuses.begin();
                                 bonus != bonuses.end() && result == keseOK; ++bonus) {
                                number = *bonus;
                                result = DAT_009434d0.Write(number);
                                checksum += *bonus;
                            }
                        }
                    }
                }
                if (result != keseOK)
                    gResource->GetString(kStringCantWrite, error);
            } else
                gResource->GetString(kStringCantWrite, error);
        } else
            gResource->GetString(kStringCantCreate, error);
    }
    if (result != keseOK)
        DAT_009434d0.Delete();
    else if (DAT_0094351d == true) {
        for (player = 1; player < EEWorld::DAT_00918300.mPlayerCount; player++) {
            if (EEWorld::DAT_00918300.GetPlayer(player)->mUnknown7ac + ".civ" == file)
                players.push_back(player);
        }
        if (players.size() > 0) {
            EEAResetAllPlayerInfo *action = new EEAResetAllPlayerInfo(players);

            gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
        }
    }
    DAT_009434d0.Close();
    if (error.GetLength() == 0) {
        if (closes)
            FUN_006670da();
    } else
        gUIManager->FUN_0065c6a9(error, 1, 0, NULL, true);
}

S32 FUN_0066838a(const UString &name)
{
    std::vector<unsigned short> bonuses;
    UWideString nameInFile;
    S32 result = FUN_006685be(name, FUN_00667d5a(false), nameInFile, bonuses);

    if (result != keseOK)
        result = FUN_006685be(name, FUN_00667d5a(true), nameInFile, bonuses);
    if (result == keseOK) {
        DAT_00943518->FUN_006652de();
        DAT_00943518->FUN_00665500(nameInFile);
        DAT_0094351f = true;
        if (FUN_0066793f()) {
            for (std::vector<unsigned short>::iterator bonus = bonuses.begin(); bonus != bonuses.end(); ++bonus)
                FUN_00668ddc(*bonus);
        } else
            result = kErrorNotFound;
    }
    return result;
}

S32 FUN_00668465(const UString &name, EEPlayer *player)
{
    std::vector<unsigned short> bonuses;
    UWideString nameInFile;
    S32 nameString;
    U32 cost;
    S32 result = FUN_006685be(name, FUN_00667d5a(false), nameInFile, bonuses);

    if (result != keseOK)
        result = FUN_006685be(name, FUN_00667d5a(true), nameInFile, bonuses);
    else {
        DAT_00913bd8.FUN_0066987e(UWideString(name), nameInFile, bonuses, &nameString);
        if (nameString != 0)
            gResource->GetString(nameString, nameInFile);
    }
    if (result == keseOK) {
        Class_0052198c &civilization = player->mUnknown468;

        civilization.mBonuses.clear();
        civilization.mPoints = civilization.mAllPoints;
        civilization.FUN_00521ea7(0);
        civilization.FUN_00521eb4(nameInFile);
        for (std::vector<unsigned short>::const_iterator bonus = bonuses.begin(); bonus != bonuses.end(); ++bonus) {
            civilization.FUN_005219f8(*bonus, &cost, NULL);
            civilization.FUN_00521ea7(civilization.FUN_004a9a9e() + cost);
            civilization.FUN_00521c4b(*bonus, player->mPlayerNumber, true);
        }
        civilization.FUN_00521e9d(0);
    }
    return result;
}
S32 FUN_006685be(const UString &name, const UString &directory, UWideString &nameInFile, std::vector<unsigned short> &bonuses)
{
    FSFileSpec *file = NULL;
    U32 length = 0;
    U32 read = 0;
    U32 count = 0;
    U32 bonus;
    S32 result;

    DAT_009434d0.Close();
    if (DAT_0091978c->FindFile(directory + name + DAT_00943488, file) != keseOK) {
        file = new FSFileSpec;
        DAT_009434d0.SetVolume(gStartupVolume);
        DAT_009434d0.SetDirectory(directory);
        DAT_009434d0.SetFile(name + DAT_00943488);
        *file = DAT_009434d0;
    }
    result = file->Open(kfsaRead);
    if (result == keseOK) {
        result = file->Read(length);
        if (result == keseOK) {
            if (length == 0)
                nameInFile = "";
            else {
                char text[kLongestName];

                memset(text, 0, sizeof(text));
#ifdef PORT
                // the original reads a longer one over the stack
                if (length >= sizeof(text))
                    result = kErrorFailed;
                else
#endif
                if (file->Read(text, length, read) == keseOK)
                    nameInFile = text;
            }
#ifdef PORT
            if (result == keseOK)
#endif
            result = file->Read(count);
            if (result == keseOK) {
                for (U32 i = 0; i < count && result == keseOK; i++) {
                    result = file->Read(bonus);
#ifdef PORT
                    if (result == keseOK && (bonus > 0xffff || !DAT_00913bd8.FUN_006699d1(bonus, NULL, NULL)))
                        continue;                   // there is none like it
#endif
                    if (result == keseOK)
                        bonuses.push_back(bonus);
                }
            }
        }
    }
    if (file != NULL)
        file->Close();
    delete file;
    return result;
}

void FUN_00668783(unsigned char player, const UWideString &name, const std::vector<unsigned short> &upgrades)
{
    UWideString format;
    UWideString text;
    EEPlayer *buyer = EEWorld::DAT_00918300.GetPlayer(player);
    S32 nameString = 0;
    bool isAllowed;
    bool isUnchanged;

    if (EEWorld::DAT_00918300.mOptions.FUN_00524ebb())
        isAllowed = !buyer->mUnknownb47;
    else
        isAllowed = true;
    if (!EEWorld::DAT_00918300.mOptions.mAllowCustomCivs && !EEWorld::DAT_00918300.mOptions.mField_409
        && !gUIManager->mUnknown13c)
        isUnchanged = DAT_00913bd8.FUN_0066987e(name, name, upgrades, &nameString);
    else
        isUnchanged = true;
#ifdef PORT
    // the checksum is only a sum, which others have, too: what this game's own file says counts
    if (nameString != 0) {
        UWideString nameInFile;
        std::vector<unsigned short> bonuses;

        if (FUN_006685be(UString(name), FUN_00667d5a(true), nameInFile, bonuses) == keseOK)
            isUnchanged = isUnchanged && bonuses == upgrades;
    }
#endif
    if (isAllowed && isUnchanged && buyer->mUnknown468.FUN_00521a57(upgrades)) {
        EEMCivUpgradesPurchased *message = new EEMCivUpgradesPurchased(player, upgrades, name, nameString);

        if (DAT_0091984c->GetIsMultiplayerSession())
            DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
        else {
            message->Execute();
            message->Dereference();
        }
    } else {
        gResource->GetString(kStringRefused, format);
        sprintf(text, format, (const char *)buyer->mName, (const char *)name,
                (const char *)EEWorld::DAT_00918300.GetOwnPlayer()->mName);
        DAT_0091984c->ProcessLocalUserInput(new EEMSelectPlayerChatType((S32)0), kNESlotAll);
        DAT_0091984c->ProcessLocalUserInput(new EEMInGameChat(text), kNESlotAll);
        gPhysicsThread->FUN_005531c2(0, 1);
    }
}

void FUN_00668925(bool isForScenario)
{
    DAT_0094351d = isForScenario;
}

void FUN_0066892f()
{
    DAT_00943518 = new EECBEditableCivilization(&EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown468,
                                                EEWorld::DAT_00918300.mOwnPlayer);
}

S32 FUN_00668967()
{
    UWideString name;
    UString directory;
    UIEvent *event;
    S32 result;
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

    if (player != NULL) {
        if (DAT_0091986c) {
            DAT_0094351e = false;
            DAT_0094351f = false;
            event = new EEUIECBShowOrHideButtons(false, true, true, true, true);
        } else {
            DAT_0094351e = player->mUnknownb45;
            if (EEWorld::DAT_00918300.mOptions.FUN_00524ebb()) {
                DAT_0094351f = false;
                player->mUnknownb45 = true;
                if (!player->mUnknownb46)
                    event = new EEUIECBShowOrHideButtons(true, false, true, false, false);
                else
                    event = new EEUIECBShowOrHideButtons(false, true, false, false, false);
            } else
                event = new EEUIECBShowOrHideButtons(true, true, false, false, false);
        }
    } else {
        event = new EEUIECBShowOrHideButtons(false, true, true, true, false);
        DAT_0094351e = false;
    }
    form->SetFormOpenEvent(event);
    if (event != NULL)
        event->Dereference();
    event = new EEUIECBCleanUp;
    form->SetFormCloseEvent(event);
    event->Dereference();
    result = FUN_00667196();
    if (result == keseOK) {
        result = FUN_00667e05();
        if (result == keseOK) {
            result = FUN_006670e8(DAT_00943518->FUN_0066543e());
            if (result == keseOK) {
                if (!EEWorld::DAT_00918300.mOptions.FUN_00524e74(name))
                    name = DAT_00943518->FUN_0066543a();
                result = FUN_006671d9(name);
                if (result == keseOK) {
                    FUN_004f43a5(FUN_00667cf0());
                    FUN_00667243(DAT_00943518->FUN_004a7482(), DAT_00943518->FUN_00665432());
                    DAT_009434d0.SetVolume(gStartupVolume);
                    directory = FUN_00667e74();
                    DAT_009434d0.SetDirectory(directory);
                    FUN_00667a8a(false);
                }
            }
        }
    }
    return result;
}

S32 EEUIECBCleanUp::ProcessEvent(UIForm *, UIEntity *)
{
    delete DAT_00943518;
    DAT_00943518 = NULL;
    return 0;
}

S32 EEUIECBShowOrHideButtons::ProcessEvent(UIForm *, UIEntity *)
{
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);

    if (mShowsAccept)
        form->GetControl(17)->SetDisplayMode(kDisplayShown);
    else
        form->GetControl(17)->SetDisplayMode(kDisplayHidden);
    if (mShowsExit)
        form->GetControl(16)->SetDisplayMode(kDisplayShown);
    else
        form->GetControl(16)->SetDisplayMode(kDisplayHidden);
    if (mShowsLoad)
        form->GetControl(2)->SetDisplayMode(kDisplayShown);
    else
        form->GetControl(2)->SetDisplayMode(kDisplayHidden);
    if (mShowsSave)
        form->GetControl(15)->SetDisplayMode(kDisplayShown);
    else
        form->GetControl(15)->SetDisplayMode(kDisplayHidden);
    if (mHidesPoints)
        FUN_00667082();
    return 0;
}

S32 FUN_00668cb2()
{
    std::vector<UWideString> lines;
    UWideString text;
    S32 result;

    if (FUN_00667cf0())
        result = FUN_0066754b();
    else {
        result = gResource->GetString(kStringCantLoad, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
    return result;
}

S32 FUN_00668d28()
{
    return FUN_006675be();
}

S32 FUN_00668d2d()
{
    S32 result = EEWorld::DAT_00918300.FUN_0052f7f6();

    DAT_0094351c = result == keseOK;
    if (result == kErrorFailed || result == kGameIsPaused || result == keseOK) {
        FUN_0066892f();
        FUN_00668925(false);
        result = FUN_00668967();
        if (result == keseOK)
            EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb46 = true;
    }
    return result;
}

S32 FUN_00668d7b(Class_0052198c *civilization, bool isForScenario)
{
    S32 result = EEWorld::DAT_00918300.FUN_0052f7f6();

    DAT_0094351c = result == keseOK;
    if (result == kErrorFailed || result == kGameIsPaused || result == keseOK) {
        DAT_00943518 = new EECBCivilizationCreator(civilization, DAT_0091986c);
        FUN_00668925(isForScenario);
        result = FUN_00668967();
    }
    return result;
}

S32 FUN_00668ddc(unsigned short bonus)
{
    unsigned short bought = 0;
    U32 firstCost;
    U32 costIncrease;
    S32 result = kErrorNotSupported;

    FUN_004f43a5(FUN_00667cf0());
    if (FUN_00667cf0()) {
        result = keseOK;
        if (bonus == 0) {
            if (!FUN_00667033(true, bought, firstCost, costIncrease)) {
                result = kErrorNotFound;
                goto end;
            }
        } else
            bought = bonus;
        if (DAT_00943518->FUN_00665446(bought)) {
            result = FUN_00667af4(bonus);
            if (result == keseOK)
                FUN_00667243(DAT_00943518->FUN_004a7482(), DAT_00943518->FUN_00665432());
        } else
            gSoundManager->Play(DAT_00943498, 1.0f, 0.0f, 1.0f, false, NULL);
    }
end:
    return result;
}

S32 FUN_00668e9e()
{
    std::vector<unsigned short> before;
    unsigned short bonus;
    U32 firstCost;
    U32 costIncrease;
    S32 result = kErrorNotFound;

    FUN_004f43a5(FUN_00667cf0());
    if (FUN_00667cf0() && FUN_00667033(false, bonus, firstCost, costIncrease)) {
        before = DAT_00943518->FUN_0066543e();
        for (std::vector<unsigned short>::const_iterator i = before.begin(); i != before.end(); ++i) {
            if (*i == bonus)
                return result;
        }
        DAT_00943518->FUN_00665484(bonus);
        result = FUN_00667b45(0);
        if (result == keseOK)
            FUN_00667243(DAT_00943518->FUN_004a7482(), DAT_00943518->FUN_00665432());
    }
    return result;
}

S32 FUN_00668f57(UIForm *form, UIEntity *)
{
    UWideString text;
    S32 result = gResource->GetString(kStringDelete, text);

    if (result == keseOK)
        gUIManager->FUN_0065c6e5(text, 1, (UPTR)form, FUN_00668faa, NULL);
    return result;
}

void FUN_00668faa(UPTR form)
{
    UWideString text;
    FSFileSpec file;
    UIFileListBox *files = NULL;
    U32 index = 0;

    if (FUN_00666e29((UIForm *)form, files) && files->GetCurrentSelection(index) == keseOK
        && files->DeleteSelectedFile() != keseOK) {
        gResource->GetString(kStringCantDelete, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
}

S32 FUN_0066903a(UIForm *form)
{
    UWideString text;
    S32 result = gResource->GetString(kStringPointsLeft, text);

    if (result == keseOK)
        gUIManager->FUN_0065c6e5(text, 1, (UPTR)form, FUN_0066908d, NULL);
    return result;
}

void FUN_0066908d(UPTR)
{
    UWideString name;
    bool isAccepted = FUN_00667cf0() && FUN_00667d0b();

    if (isAccepted && DAT_00943518 != NULL && DAT_00943518->FUN_0066542a()) {
        if (EEWorld::DAT_00918300.mOptions.FUN_00524e74(name)) {
            if (FUN_006671d9(name) == keseOK) {
                FUN_00667cfb(name);
                FUN_00667d16(true);
            }
        } else {
            if (!DAT_0094351f) {
                gResource->GetString(kStringCustomName, name);
                FUN_00667cfb(name);
            }
            FUN_00667d16(true);
        }
    } else
        FUN_00667d16(isAccepted);
}

UString DAT_00943488(".civ");
UString DAT_00943478("Civilizations");

S32 FUN_004f43a5(bool)
{
    return 0;
}
