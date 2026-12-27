// Forms outside the main game's: what their opening puts on the controls
#include "Replace.h"
#include "SmallWorld.h"

#include <typeinfo>

#define private public
#define protected public
#include "../../src/lle/FileSystem.h"
#include "../../src/lle/GEBitmap.h"
#include "../../src/lle/GEText.h"
#include "../../src/lle/UIBitmap.h"
#include "../../src/lle/UIButton.h"
#include "../../src/lle/UIForm.h"
#include "../../src/lle/UITextLabel.h"
#include "../../src/lle/UWideString.h"
#undef private
#undef protected

static const S32 kControls = 187;       // of the largest form here
static const U32 kDynamicCast = 0x683720;

// A control of any class: whatever is done with it is noted
struct AnyControl {
    U32 *mFunctions;
    U32 mBytes[255];
};

static Test *sForms;
static AnyControl sControls[kControls];
static UIControl *sControlPointers[kControls];
static Made<UIForm> sForm;
static Made<GEText> sTexts[kControls];
static Made<GEBitmap> sBitmaps[kControls];
static U32 sLines;

extern "C" void *__cdecl __RTDynamicCast(void *, long, void *, void *, int);

static U32 LowLevel(const char *name)
{
    return (U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), name);
}

static void PutControl(const char *what, const void *control)
{
    sForms->Put(what);
    sForms->Put((S32)((const AnyControl *)control - sControls));
}

static void *__cdecl CastControl(void *control, long, void *, void *to, int)
{
    // the pointers to the texts and pictures are where the class that is asked for has them
    AnyControl *any = (AnyControl *)control;
    S32 number = any - sControls;
    const char *name = ((const type_info *)to)->name();

    PutControl(name, control);
    if (strcmp(name, "class UIBitmap") == 0)
        ((UIBitmap *)control)->mBitmap = sBitmaps[number];
    else if (strcmp(name, "class UITextLabel") == 0)
        ((UITextLabel *)control)->mText = sTexts[number];
    else if (strcmp(name, "class UIButton") == 0)
        ((UIButton *)control)->mText = sTexts[number];
    return control;
}

static void __fastcall TakeBgColor(void *control, int, const GEColor &color)
{
    PutControl("color", control);
    sForms->Put(&color, sizeof(color));
}

static void __fastcall TakeMode(void *control, int, U32 mode)
{
    PutControl("mode", control);
    sForms->Put(mode);
}

static void __fastcall TakeEvent(void *control, int, U32 trigger, UIEvent *event)
{
    PutControl("event", control);
    sForms->Put(trigger);
    sForms->Put(typeid(*event).name());
}

static void __fastcall TakeNumber(void *control, int, S32 number)
{
    PutControl("number", control);
    sForms->Put(number);
}

static void __fastcall TakeLabelText(void *control, int, const UWideString &text, bool isKept)
{
    PutControl("text", control);
    sForms->Put((const char *)text);
    sForms->Put(isKept);
}

static void __fastcall TakeButtonText(void *control, int, const UWideString &text, GEFont *font)
{
    PutControl("button", control);
    sForms->Put((const char *)text);
    sForms->Put((U32)font);
}

static void __fastcall TakeChecked(void *control, int, bool isChecked)
{
    PutControl("checked", control);
    sForms->Put(isChecked);
}

static void __fastcall TakeDisabled(void *control, int, bool isDisabled)
{
    PutControl("disabled", control);
    sForms->Put(isDisabled);
}

static void __fastcall TakeCorners(void *bitmap, int, GETextureCoordinate &topLeft, GETextureCoordinate &topRight,
                                   GETextureCoordinate &bottomLeft, GETextureCoordinate &bottomRight)
{
    sForms->Put("corners");
    sForms->Put((S32)((Made<GEBitmap> *)bitmap - sBitmaps));
    sForms->Put(&topLeft, sizeof(topLeft));
    sForms->Put(&topRight, sizeof(topRight));
    sForms->Put(&bottomLeft, sizeof(bottomLeft));
    sForms->Put(&bottomRight, sizeof(bottomRight));
}

static S32 __fastcall GiveString(void *, int, S32 id, UWideString &text)
{
    char name[16];

    sprintf(name, "#%d", id);
    text = name;
    return 0;
}

static void __fastcall NoteDeleteAll(void *list, int)
{
    PutControl("empty", list);
    sLines = 0;
}

static void __fastcall NoteLine(void *list, int, const UWideString &line)
{
    PutControl("line", list);
    sForms->Put((const char *)line);
    sLines++;
}

static void __fastcall NoteSelection(void *list, int, U32 index, bool shouldTrigger, bool shouldScroll)
{
    PutControl("select", list);
    sForms->Put(index);
    sForms->Put(shouldTrigger);
    sForms->Put(shouldScroll);
}

static U32 __fastcall CountLines(void *)
{
    return sLines;
}

static UIForm *__fastcall GiveForm(void *, int, U32 id)
{
    sForms->Put("form");
    sForms->Put(id);
    return sForm;
}

static void __fastcall NoteMessage(void *, int, const UWideString &text, S32 alignment, U32 argument, void (*)(U32),
                                   bool isShown)
{
    sForms->Put("message");
    sForms->Put((const char *)text);
    sForms->Put(alignment);
    sForms->Put(argument);
    sForms->Put(isShown);
}

static U32 __cdecl IsOfTheGame(const UWideString &name)
{
    sForms->Put((const char *)name);
    return ((const char *)name)[0] == 'E';
}

static void SetForm(Test &t)
{
    static U32 sFunctions[64];

    sForms = &t;
    sFunctions[23] = (U32)TakeBgColor;
    sFunctions[26] = (U32)TakeMode;
    sFunctions[34] = (U32)NoteLine;
    sFunctions[36] = (U32)NoteSelection;
    sFunctions[38] = (U32)NoteDeleteAll;
    for (S32 i = 0; i < kControls; i++) {
        sControls[i].mFunctions = sFunctions;
        sControlPointers[i] = (UIControl *)&sControls[i];
    }
    sForm->mControls = sControlPointers;
    Replace(LowLevel("?SetTriggerEvent@UIControl@@QAEXKPAVUIEvent@@@Z"), TakeEvent);
    Replace(LowLevel("?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z"), GiveString);
}

static bool __fastcall IsPerson(EEPlayer *player)
{
    return player->mUnknownb1c != 0;
}

// The table of the players: who is there, what he is, and the events
DIFFTEST(OpenDiplomacy, "EEUIEDSOpen::ProcessEvent")
{
    static const char *const kNames[] = { "Ada", "Bob", "Cid", "" };
    static Made<EEPlayer> sSixteen[17];
    static U32 sFunctions[128];
    static const S32 kSlots[] = { 0, 0xfe, 0xff, 0xff };
    S32 (__fastcall *open)(void *, int, UIForm *, UIEntity *);
    S32 i;
    S32 j;

    t.Function(open);
    SetForm(t);
    Replace(kDynamicCast, CastControl);
    WriteJump((void *)__RTDynamicCast, CastControl);
    Replace(LowLevel("?SetText@UITextLabel@@QAEXJ@Z"), TakeNumber);
    Replace(LowLevel("?SetText@UITextLabel@@AAEXABVUWideString@@_N@Z"), TakeLabelText);
    Replace(LowLevel("?SetText@UIButton@@QAEXABVUWideString@@PAVGEFont@@@Z"), TakeButtonText);
    Replace(LowLevel("?SetChecked@UICheckBox@@QAEX_N@Z"), TakeChecked);
    Replace(LowLevel("?SetDisabled@UICheckBox@@QAEX_N@Z"), TakeDisabled);
    Replace(LowLevel("?SetTextureCoordinates@GEBitmap@@QAEXAAVGETextureCoordinate@@000@Z"), TakeCorners);
    sFunctions[29] = (U32)IsPerson;
    for (i = 0; i < 17; i++) {
        EEPlayer *player = sSixteen[i];

        *(U32 **)player = sFunctions;
        new (&player->mName) UWideString;
        new (&player->mUnknown468.mName) UWideString;
        player->mPlayerNumber = i;
        EEWorld::DAT_00918300.mPlayers[i] = player;
    }
    while (t.Case(300)) {
        EEWorld::DAT_00918300.mPlayerCount = t.Random(2, 16);
        EEWorld::DAT_00918300.mOwnPlayer = t.Random(1, EEWorld::DAT_00918300.mPlayerCount - 1);
        EEWorld::DAT_00918300.mUnknownb9f = t.OneIn(3);
        for (i = 0; i < 17; i++) {
            EEPlayer *player = sSixteen[i];

            player->mName = kNames[t.Random(0, 3)];
            player->mUnknown468.mName = kNames[t.Random(0, 3)];
            player->mUnknowna30 = t.Random(0, 2);
            player->mUnknown467 = t.OneIn(4);
            player->mUnknown464 = kSlots[t.Random(0, 3)];
            player->mUnknownb1c = t.Random(0, 1);
            player->mColor = GEColor(t.RandomFloat(), t.RandomFloat(), t.RandomFloat());
            for (j = 0; j < 7; j++)
                player->mResources[j] = t.Random(0, 99999);
            for (j = 0; j < 17; j++) {
                player->mIsEnemy[j] = t.Random(0, 1);
                player->mUnknownb2c[j] = t.OneIn(2);
            }
        }
        for (i = 0; i < kControls; i++) {
            sTexts[i].Clear();
            sTexts[i]->mFont = (GEFont *)i;
        }
        t.Put(open(NULL, 0, sForm, NULL));
        for (i = 0; i < kControls; i++)
            t.Put(&sTexts[i]->mFgColor, sizeof(GEColor));
    }
}

// The list of the campaigns that are in the directory and aren't the game's own
DIFFTEST(OpenCustomCampaigns, "EEUIECCCEFormOpen::ProcessEvent")
{
    static const char *const kFiles[] = { "Ada.ssa", "bob.SSA", "EEcid.ssa", "x.ssa", "Eve.ssa", ".ssa", "dora.ssab",
                                          "fay.txt" };
    static const char *sDirectory = t.EmptyDirectory();
    S32 (__fastcall *open)(void *, int, UIForm *, UIEntity *);
    char path[MAX_PATH];
    S32 i;

    t.Function(open);
    SetForm(t);
    Replace(LowLevel("?GetFormByID@UIManager@@QBEPAVUIForm@@K@Z"), GiveForm);
    Replace(LowLevel("?GetLineCount@?$UIListBox@VUWideString@@@@QBEKXZ"), CountLines);
    Replace(t, "EECampaignFormManager::FUN_00675bfd", IsOfTheGame);
    Replace(t, "EEUIManager::FUN_0065c6a9", NoteMessage);
    gStartupVolume = UString("");
    gStartupDirectory = UString(sDirectory);
    sprintf(path, "%sdata", sDirectory);
    CreateDirectory(path, NULL);
    sprintf(path, "%sdata\\Campaigns", sDirectory);
    CreateDirectory(path, NULL);
    while (t.Case(40)) {
        U32 which = t.OneIn(8) ? 0 : t.Random();

        for (i = 0; i < 8; i++) {
            sprintf(path, "%sdata\\Campaigns\\%s", sDirectory, kFiles[i]);
            if (which & 1 << i)
                fclose(fopen(path, "wb"));
            else
                remove(path);
        }
        sLines = 7;
        t.Put(open(NULL, 0, sForm, NULL));
    }
}
