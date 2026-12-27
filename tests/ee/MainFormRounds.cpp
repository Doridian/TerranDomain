// The main form in each round: what it shows of the player and of the world, what is
// placed under the mouse, the lines of what is said, and the units that it makes for
// testing. The controls and the library's functions for them only note what they are told.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/lle/GEBitmap.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GEText.h"
#include "../../src/lle/ISKeyboard.h"
#include "../../src/lle/InputSystem.h"
#include "../../src/lle/SESoundManager.h"
#include "../../src/lle/UIBitmap.h"
#include "../../src/lle/UIComboBox.h"
#include "../../src/lle/UIListBox.h"
#include "../../src/lle/UIManager.h"
#include "../../src/lle/UITextLabel.h"
#include "../../src/lle/UResourceFile.h"
#include "../../src/ee/EEAScroll.h"
#include "../../src/ee/EEMessages.h"
#include "../../src/ee/EEMouse.h"
#include "../../src/ee/EEScenarioManager.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EEServer.h"
#include "../../src/ee/EETeam.h"
#include "../../src/ee/EEUICChatLine.h"
#include "../../src/ee/EEUIFMainGame.h"
#include "../../src/ee/EEUIFMGGroup.h"
#undef private
#undef protected

#include <new.h>

const S32 kControls = 256;
const S32 kManyPlayers = 9;

static Made<EEUIFMainGame> sForm;
static Made<UIManager> sManager;
static Made<EEMouse> sMouse;
static Made<EEServer> sServer;
static Made<EEPlayer> sMany[kManyPlayers];
static U32 sControls[kControls][sizeof(UIListBoxUWideString) / 4];  // each is as large as the largest
static UIControl *sControlPointers[kControls];
static Virtuals sControlVirtuals;

static void WatchLibrary(const char *mangled, void *by)
{
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), mangled), by);
}

template <class T>
static T *ControlAs(S32 index, T *) { return (T *)sControls[index]; }
#define CONTROL(TYPE, INDEX) ControlAs(INDEX, (TYPE *)0)

static void PutControl(const void *control) { sTest->Put((S32)(((U32 *)control - sControls[0]) / (sizeof(sControls[0]) / 4))); }

static S32 PlayerIndex(const void *player)
{
    S32 i;
    for (i = 0; i < kManyPlayers && (void *)(EEPlayer *)sMany[i] != player; i++)
        ;
    return player == NULL ? -1 : i;
}

static void __fastcall SetDirty(UIControl *control, int, bool isDirty)
{
    sTest->Put("dirty");
    PutControl(control);
    sTest->Put(isDirty);
}

static void __fastcall SetDisplayMode(UIControl *control, int, U32 mode)
{
    sTest->Put("display");
    PutControl(control);
    sTest->Put(mode);
}

static void PutText(const UWideString &text) { sTest->Put((const char *)text); }

// the form with its controls, and eight players of whom some are missing
static void StartRounds(Test &t)
{
    sTest = &t;
    sControlVirtuals.Fill(Watch("another of a control", ":v"));
    sControlVirtuals.Set(0x64 / 4, SetDirty);
    sControlVirtuals.Set(0x68 / 4, SetDisplayMode);
}

static void MakeRounds(Test &t)
{
    S32 i;

    MakeWorld(t);
    sForm.Clear();
    memset(sControls, 0, sizeof(sControls));
    for (i = 0; i < kControls; i++) {
        sControlPointers[i] = CONTROL(UIControl, i);
        sControlVirtuals.Give(sControls[i]);
    }
    sForm->mControls = sControlPointers;
    sForm->mManager = sManager;
    for (i = 0; i < kManyPlayers; i++) {
        sMany[i].Clear();
        sMany[i]->mPlayerNumber = i;
        EEWorld::DAT_00918300.mPlayers[i] = sMany[i];
    }
    EEWorld::DAT_00918300.mOwnPlayer = t.Random(1, 3);
    DAT_0091984c = (NESynchronousCommunications *)(EEServer *)sServer;
    gMouse = sMouse;
    sMouse->mPosition.SetXY(t.RandomFloat(0.0f, 800.0f), t.RandomFloat(0.0f, 600.0f));
}

// --- the units for testing --------------------------------------------------------

static U32 sKeyEntities[2];                 // shift and control
static bool sKeyValues[2];
static Virtuals sKeyboardVirtuals, sEntityVirtuals, sSessionVirtuals;

static S32 __fastcall GetKey(void *, int, U32 key, void *&entity)
{
    sTest->Put(key);
    entity = &sKeyEntities[key == 0xe1 ? 0 : 1];
    return 0;
}

static S32 __fastcall KeyValue(U32 *entity, int)
{
    sTest->Put("value");
    sTest->Put((S32)(entity - sKeyEntities));
    return sKeyValues[entity - sKeyEntities];
}

static S32 __fastcall PostUnit(void *, int, EEMHackANewUnit *message, unsigned char slot)
{
    sTest->Put("post");
    sTest->Put((U32)message->mType);
    sTest->Put(message->mObject);
    sTest->Put(&message->mPoint, sizeof(message->mPoint));
    sTest->Put((U32)message->mPlayer);
    sTest->Put((U32)slot);
    return 0;
}

static S32 sChoice;
static U32 sChosen;

static S32 __fastcall ChosenLine(UIControl *control, int, U32 &index)
{
    sTest->Put("selection");
    PutControl(control);
    index = sChosen;
    return sChoice;
}

DIFFTEST(MakesUnits, "Class_0064c3a1::FUN_0064c561")
{
    static Made<Class_0064c3a1> sMaker;
    static Made<ISKeyboard> sKeyboard;
    static U32 sClassNumbers[4] = { 3, 8, 20, 41 };
    void (Class_0064c3a1::*make)(const GE2DPoint &);

    t.Function(make);
    StartRounds(t);
    sKeyboardVirtuals.Fill(GetKey);
    sKeyboardVirtuals.Give((U32 *)(ISKeyboard *)sKeyboard);
    gISKeyboard = sKeyboard;
    sEntityVirtuals.Fill(Watch("another of a key", ":v"));
    sEntityVirtuals.Set(3, KeyValue);
    sEntityVirtuals.Give(&sKeyEntities[0]);
    sEntityVirtuals.Give(&sKeyEntities[1]);
    sSessionVirtuals.Fill(Watch("another of the session", ":v"));
    sSessionVirtuals.Set(0x18 / 4, PostUnit);
    sSessionVirtuals.Give((U32 *)(EEServer *)sServer);
    WatchLibrary("?GetCurrentSelection@?$UIListBox@VUWideString@@@@QBEJAAK@Z", ChosenLine);
    Watch(t, "Class_0064c3a1::FUN_0064c866", ":r");
    while (t.Case(5000)) {
        static const S32 sResults[] = { 0, 0, 9, 13 };
        U32 *classes = (U32 *)&sMaker->mClasses;        // the vector's begin and ends

        MakeRounds(t);
        for (S32 i = 0; i < 2; i++)
            EEWorld::DAT_00918300.mPlayers[t.Random(4, 8)] = NULL;
        classes[1] = (U32)sClassNumbers;
        classes[2] = classes[3] = (U32)(sClassNumbers + 4);
        sMaker->mForm = sForm;
        sMaker->mState = t.OneIn(5) ? t.Random(0, 2) : 1;
        CONTROL(UIComboBox, 99)->mListBox = (UILBString *)CONTROL(UIListBoxUWideString, 5);
        sKeyValues[0] = t.OneIn(3);
        sKeyValues[1] = !t.OneIn(4);
        sChoice = sResults[t.Random(0, 3)];
        sChosen = t.Random(0, 3);
        GE2DPoint point(t.RandomFloat(0.0f, 10.0f), t.RandomFloat(0.0f, 10.0f));
        (sMaker->*make)(point);
    }
}

// --- the lines of what is said ------------------------------------------------------

static U32 __fastcall ShowLine(EEUICChatLine *line, int, const GEColor &color, const UWideString &name,
                               const UWideString &text, U32 time)
{
    U32 length = text.GetLength();

    sTest->Put("says");
    PutControl(line);
    sTest->Put(&color, sizeof(color));
    PutText(name);
    PutText(text);
    sTest->Put(time);
    line->mDisplayMode = kDisplayShown;
    // never none, or it would have no end
    return length < 2 || sTest->OneIn(2) ? length : sTest->Random(1, length - 1);
}

static void __fastcall TakeLine(EEUICChatLine *line, int, EEUICChatLine *other)
{
    sTest->Put("takes");
    PutControl(line);
    PutControl(other);
    line->mDisplayMode = other->mDisplayMode;
}

DIFFTEST(Chat, "EEUIFMainGame::FUN_0064dd8d")
{
    void (EEUIFMainGame::*say)(const GEColor &, const UWideString &, const UWideString &, U32);

    t.Function(say);
    StartRounds(t);
    Replace(t, "EEUICChatLine::FUN_006410d8", ShowLine);
    Replace(t, "EEUICChatLine::FUN_00640eb8", TakeLine);
    while (t.Case(5000)) {
        char letters[24];
        S32 shown = t.Random(0, 7);

        MakeRounds(t);
        for (S32 i = 0; i < 7; i++) {
            // mostly from the top without a gap, as they are in the game
            bool isShown = t.OneIn(8) ? t.OneIn(2) : i < shown;
            CONTROL(EEUICChatLine, 101 + i)->mDisplayMode = isShown ? kDisplayShown : kDisplayHidden;
        }
        t.RandomText(letters, sizeof(letters) - 1, "ab \n");
        GEColor color(t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f));
        (sForm->*say)(color, UWideString("who"), UWideString(letters), t.Random(0, 9000));
        for (S32 line = 101; line <= 107; line++)
            t.Put(CONTROL(EEUICChatLine, line)->mDisplayMode);
    }
}

// --- a round ------------------------------------------------------------------------

static bool sIsPlace;

static bool __cdecl TileUnderMouse(const GE2DPoint &mouse, RTSTile *&tile, S32 &x, S32 &y, bool isPrecise)
{
    sTest->Put("tile");
    sTest->Put(&mouse, sizeof(mouse));
    sTest->Put(isPrecise);
    tile = sTiles[0];
    x = sTest->Random(0, 8);
    y = sTest->Random(0, 8);
    return true;
}

static bool __cdecl GatePlace(const U2DPoint<S32> &tile, U32 &direction)
{
    sTest->Put("gate");
    sTest->Put(&tile, sizeof(tile));
    sTest->Put(direction);
    if (sIsPlace)
        direction = sTest->Random(0, 7);
    return sIsPlace;
}

static void __cdecl ShowGhost(float height, EEUnitClass *unitClass, EEPlayer *player)
{
    sTest->Put("ghost");
    sTest->Put(height);
    sTest->Put((U32)unitClass);
    sTest->Put(PlayerIndex(player));
}

static void __cdecl TurnGhost(const GE2DPoint &mouse, S32 &direction)
{
    sTest->Put("turn");
    sTest->Put(&mouse, sizeof(mouse));
    sTest->Put(direction);
    if (sTest->OneIn(2))
        direction = sTest->Random(0, 7);
}

static void __cdecl ShowWall(std::vector<U2DPoint<S32> > &tiles, S32 technology, U32 player)
{
    sTest->Put("wall");
    sTest->Put((U32)tiles.size());
    for (U32 i = 0; i < tiles.size(); i++)
        sTest->Put(&tiles[i], sizeof(tiles[i]));
    sTest->Put(technology);
    sTest->Put(player);
}

static U32 sLocks[2];                       // the form's and the world's, no more than their addresses

static void PutLock(const char *what, U32 *lock)
{
    sTest->Put(what);
    sTest->Put((S32)(lock - sLocks));
}

static void __fastcall Enter(U32 *lock, int) { PutLock("enter", lock); }
static void __fastcall Leave(U32 *lock, int) { PutLock("leave", lock); }

static bool sIsCurrent;
static UIForm *__fastcall CurrentForm(UIManager *, int) { return sIsCurrent ? (UIForm *)(EEUIFMainGame *)sForm : NULL; }

static void __fastcall AddRectangle(UIManager *, int, const GERectangle &rectangle, UIForm *form)
{
    sTest->Put("rectangle");
    sTest->Put(&rectangle, sizeof(rectangle));
    sTest->Put(form == sForm);
}

DIFFTEST(Round, "EEUIFMainGame::CopyData")
{
    static Made<EESelectedGroup> sGroup;
    static U32 sPanels[6][sizeof(EEUIFMGGroup) / 4];
    static Virtuals sPanelVirtuals;
    UWideString shownLines[36];             // not static: the test counts what is on the heap
    S32 (EEUIFMainGame::*round)();
    bool *isSelected;
    S32 i;

    t.Function(round);
    t.Find("DAT_009428ac", isSelected);
    StartRounds(t);
    sPanelVirtuals.Fill(Watch("another of a panel", ":v"));
    sPanelVirtuals.Set(1, Watch("panel's numbers", ":v"));
    sPanelVirtuals.Set(4, Watch("panel's units", ":v"));
    sPanelVirtuals.Set(5, Watch("panel can't wait", ":b"));
    for (i = 0; i < 6; i++)
        sPanelVirtuals.Give(sPanels[i]);
    WatchLibrary("?Enter@TSCriticalSection@@QAEXXZ", Enter);
    WatchLibrary("?Leave@TSCriticalSection@@QAEXXZ", Leave);
    WatchLibrary("?GetCurrentForm@UIManager@@QBEPAVUIForm@@XZ", CurrentForm);
    WatchLibrary("?AddDirtyRectangle@UIManager@@QAEXABVGERectangle@@PAVUIForm@@@Z", AddRectangle);
    WatchLibrary("?Poll@TMPoll@@QAEKXZ", Watch("poll", ":r"));
    WatchLibrary("?CopyData@UIForm@@MAEJXZ", Watch("form's", ":r"));
    Watch(t, "EEUIFMainGame::FUN_0064fd4e", ":v");
    Watch(t, "EEAScroll::FUN_004051a0", "x:b");
    Watch(t, "EEGroup::FUN_004039d7", ":u");
    Watch(t, "EEUnitPicker::FUN_0050ec37", "xb:u");
    Watch(t, "RTSUnit::FUN_004fcad3", "@:v");
    Watch(t, "EEWorld::FUN_0052e1ad", ":v");
    Watch(t, "FUN_005f4dda", "_x:v");
    Replace(t, "FUN_0066322b", TileUnderMouse);
    Replace(t, "FUN_00603069", GatePlace);
    Replace(t, "FUN_005f47f4", ShowGhost);
    Replace(t, "FUN_005f5224", TurnGhost);
    Replace(t, "FUN_00629d75", ShowWall);
    while (t.Case(5000)) {
        static const U32 sModes[] = { kModeGate, kModeGate, kModeWall, kModeWall, kModeCalamity, kModeUsual, kModeCinematic };
        U32 *lines;

        MakeRounds(t);
        EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
        if (t.OneIn(2))
            player->mPredictedSelection = sGroup;
        if (t.OneIn(2))
            player->mUnknown9dc = sThings[0];
        if (t.OneIn(6))
            EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer] = NULL;
        *isSelected = t.OneIn(2);
        DAT_00919470.SetViewRectangle(GERectangle(GE2DPoint(1.0f, 2.0f), GE2DPoint((float)t.Random(640, 1600), (float)t.Random(480, 1200))));
        sIsCurrent = t.OneIn(2);
        sIsPlace = t.OneIn(2);
        for (i = 0; i < 36; i++) {
            char letters[8];

            t.RandomText(letters, sizeof(letters) - 1, "abc");
            new (&sForm->mUnknown1a0[i]) UWideString(letters);
            shownLines[i] = "";
        }
        lines = (U32 *)&CONTROL(UIListBoxUWideString, 27)->mLines;
        lines[1] = (U32)shownLines;
        lines[2] = lines[3] = (U32)(shownLines + 36);
        for (i = 0; i < 6; i++)
            sForm->mGroups[i] = (EEUIFMGGroup *)sPanels[i];
        for (i = 0; i < kThings; i++) {
            sClasses[i]->mIsInSet9 = t.OneIn(2);
            sThings[i]->mTileX = t.Random(0, 8);
            sThings[i]->mTileY = t.Random(0, 8);
        }
        sForm->mErrorCriticalSection = (TSCriticalSection *)&sLocks[0];
        EEWorld::DAT_00918300.mUnknownb18 = (TSCriticalSection *)&sLocks[1];
        sForm->mUnknown5dd = t.OneIn(3);
        sForm->mUnknown5df = t.OneIn(3);
        sForm->mUnknown5cc = t.Random(0, 5);
        sForm->mUnknown5d0 = t.Random(0, 3);
        sForm->mUnknown5c0 = sModes[t.Random(0, 6)];
        sForm->mMouseCaptured = t.OneIn(3) ? CONTROL(UIControl, 1) : NULL;
        sForm->mGate.mClass = (EEUnitClass *)t.Random(1, 99);
        sForm->mGate.mDirection = t.Random(0, 7);
        sForm->mGate.mPlayer = t.Random(1, 8);
        sForm->mWall.mState = t.Random(0, 2);
        sForm->mWall.mStart.SetXY(t.Random(0, 8) + 0.5f, t.Random(0, 8) + 0.5f);
        sForm->mWall.mTechnology = t.Random(0, 99);
        sForm->mWall.mPlayer = t.Random(1, 8);
        t.Put((sForm->*round)());
        t.Put(*isSelected);
        t.Put(sForm->mUnknown5dd);
        t.Put(sForm->mUnknown5df);
        t.Put(sForm->mUnknown5d0);
        t.Put(sForm->mGate.mDirection);
        for (i = 0; i < 36; i++)
            PutText(shownLines[i]);
        for (i = 0; i < 36; i++)
            sForm->mUnknown1a0[i].~UWideString();
    }
}

// --- the numbers ----------------------------------------------------------------------

static void __fastcall SetLabel(UITextLabel *label, int, const UWideString &text, bool replaces)
{
    sTest->Put("text");
    PutControl(label);
    PutText(text);
    sTest->Put(replaces);
}

static S32 __fastcall GetString(UResourceFile *, int, S32 id, UWideString &text)
{
    sTest->Put(id);
    text = id == 0x7a32 ? "%s has %d" : "a string";
    return 0;
}

static float __fastcall FramesPerSecond(GERasterizer *, int, U32 screen)
{
    sTest->Put(screen);
    return sTest->RandomFloat(0.0f, 90.0f);
}

static void __fastcall SetColor(GEBitmap *bitmap, int, const GEColor &color)
{
    sTest->Put("color");
    sTest->Put(&color, sizeof(color));
}

static UWideString *__fastcall Clock(EEPhysics *, int, UWideString *result)
{
    sTest->Put("clock");
    return new (result) UWideString("1.0x 0:12");
}

static Made<EETeam> sTeams[4];
static U32 sWonders[4];                     // of the teams, no more than their addresses

static EEPlayer *__fastcall WonderOwner(U32 *wonders, int, U32 &time)
{
    sTest->Put("wonders");
    sTest->Put((S32)(wonders - sWonders));
    // none are the same, for which the sort has no order
    time = sTest->Random(0, 999) * 4 + (wonders - sWonders);
    return sTest->OneIn(3) ? NULL : (EEPlayer *)sMany[1 + (wonders - sWonders)];
}

DIFFTEST(Numbers, "EEUIFMainGame::FUN_0064fd4e")
{
    static Virtuals sPlayerVirtuals;
    static Made<GERasterizer> sRasterizer;
    static Made<UResourceFile> sResource;
    static Made<SESoundManager> sSound;
    static Made<EEScenarioManager> sScenario;
    static Made<GEBitmap> sBitmap;
    static Made<GEText> sTexts[5];
    UWideString shown[kControls];           // not static: the test counts what is on the heap
    UWideString *shownPointers[kControls];
    static const char *const kNames[] = { "none", "one", "two", "three", "four", "five", "six", "seven", "eight" };
    void (EEUIFMainGame::*show)();
    S32 i;

    t.Function(show);
    StartRounds(t);
    sPlayerVirtuals.Fill(Watch("another of a player", ":v"));
    sPlayerVirtuals.Set(0x7c / 4, Watch("room for units", "i:r"));
    DAT_00919794 = sRasterizer;
    gResource = sResource;
    gSoundManager = sSound;
    EEWorld::DAT_00918300.mScenarioManager = sScenario;
    new (&sScenario->mMedia.mInstructions) UWideString("        ");
    WatchLibrary("?SetText@UITextLabel@@AAEXABVUWideString@@_N@Z", SetLabel);
    WatchLibrary("?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z", GetString);
    WatchLibrary("?GetFramesPerSecond@GERasterizer@@QBEMK@Z", FramesPerSecond);
    WatchLibrary("?SetColor@GEBitmap@@QAEXABVGEColor@@@Z", SetColor);
    Watch(t, "EEPlayer::FUN_00556e11", "bb:r");
    Watch(t, "EEUIFMainGame::FUN_0064eb02", "b:v");
    Watch(t, "EEUIFMainGame::FUN_0065029e", ":v");
    Watch(t, "FUN_005c2c07", "_:r");
    Replace(t, "EEPhysics::FUN_005462e4", Clock);
    Replace(t, "EEVCWonder::FUN_0052c3f9", WonderOwner);
    while (t.Case(5000)) {
        MakeRounds(t);
        for (i = 0; i < kManyPlayers; i++) {
            sPlayerVirtuals.Give((U32 *)(EEPlayer *)sMany[i]);
            new (&sMany[i]->mName) UWideString(kNames[i]);
            sMany[i]->mColor = GEColor(i * 0.1f, 0.5f, 1.0f - i * 0.1f);
        }
        EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
        for (i = 0; i < 7; i++)
            player->mResources[i] = t.Random(0, 9);
        player->mUnknowna30 = t.OneIn(2) ? 0 : t.Random(1, 2);
        for (i = 0; i < kControls; i++) {
            UITextLabel *label = CONTROL(UITextLabel, i);
            U32 *lines = (U32 *)&label->mLines;
            char digits[16];

            // those with text; the pictures' bitmaps are elsewhere in the others
            if (i > 108)
                break;
            if (i == 24)
                sprintf(digits, "%d/%d", t.Random(0, 3), t.Random(0, 3));
            else
                sprintf(digits, "%d", t.Random(0, 9));
            shown[i] = digits;
            shownPointers[i] = &shown[i];
            lines[1] = (U32)&shownPointers[i];
            lines[2] = lines[3] = (U32)(&shownPointers[i] + 1);
            if (i >= 14 && i <= 18) {
                sTexts[i - 14].Clear();
                label->mText = sTexts[i - 14];
            }
        }
        for (i = 245; i <= 252; i++)
            CONTROL(UIBitmap, i)->mBitmap = sBitmap;
        U32 *teams = (U32 *)&EEWorld::DAT_00918300.mTeams;
        U32 count = t.Random(0, 4);
        for (i = 0; i < 4; i++)
            sTeams[i]->mVictoryCondition = (EEVCWonder *)&sWonders[i];
        teams[1] = (U32)sTeams;
        teams[2] = teams[3] = (U32)(sTeams + count);
        EEWorld::DAT_00918300.mUnknownb96 = !t.OneIn(3);
        EEWorld::DAT_00918300.mUnknownba0 = t.OneIn(4);
        EEWorld::DAT_00918300.mField_b94 = (unsigned short)t.Random(0, 0xffff);
        sManager->mScreen = t.Random(0, 3);
        sForm->mUnknown5d8 = t.Random(0, 3);
        sForm->mUnknown5d0 = t.Random(0, 5);
        sForm->mUnknown5de = t.OneIn(2);
        sSound->mIsMuted = t.OneIn(2);
        sServer->mIsGamePaused = t.OneIn(3);
        DAT_0091984c = t.OneIn(8) ? NULL : (NESynchronousCommunications *)(EEServer *)sServer;
        sScenario->mMedia.mInstructions = t.OneIn(2) ? "" : "text";
        (sForm->*show)();
        t.Put(sForm->mUnknown5d0);
        t.Put(sSound->mIsMuted);
        for (i = 0; i < 5; i++)
            t.Put(&sTexts[i]->mFgColor, sizeof(GEColor));
        for (i = 0; i < kManyPlayers; i++)
            sMany[i]->mName.~UWideString();
    }
}
