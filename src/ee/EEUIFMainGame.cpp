// The main form: the pointer over the world, what starts its modes, and the bars of a cutscene
#include "EEUIFMainGame.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESoundManager.h"
#include "../lle/TSLocks.h"
#include "../lle/UIBackground.h"
#include "../lle/UIControl.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "CivilizationBuilder.h"
#include "Class_0052aa81.h"
#include "EEABuild.h"
#include "EEACalamity.h"
#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EECCVolcano.h"
#include "EEGhostUnit.h"
#include "EEGraphicObject.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEServer.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUCBasicPriest.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitPicker.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "../lle/GEBitmap.h"
#include "../lle/InputSystem.h"
#include "../lle/ISKeyboard.h"
#include "../lle/NESynchronousServer.h"
#include "../lle/TMTimer.h"
#include "../lle/UIBitmap.h"
#include "../lle/UIBitmapBackground.h"
#include "../lle/UIButton.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIDualButton.h"
#include "../lle/UIHotKey.h"
#include "../lle/UITLScrolling.h"
#include "EEAMouseClick.h"
#include "EEAScroll.h"
#include "EEALasso.h"
#include "EEButtonObject.h"
#include "EEGraphics.h"
#include "EEMessages.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EEScenarioManager.h"
#include "EESMDialogMessage.h"
#include "EETeam.h"
#include "EEUCGate.h"
#include "EEUIBSavedGroup.h"
#include "EEUICChatLine.h"
#include "EEUICUnitIconBar.h"
#include "EEUIEMainGameEvents.h"
#include "EEUIEMGPauseGame.h"
#include "EEUIFMGGroup.h"
#include "EEUIFMGMainGroup.h"
#include "EEUISCIFormManager.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../../port/Comforts.h"
#include "../common/Edition.h"
#include "../aoc/Powers.h"
#include "../common/Look.h"
#include "UnitClassRows.h"
#endif

#include <algorithm>
#include <mbstring.h>

#define SOURCE "C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFMainGame.cpp"

const U32 kSoundPlacing = 0x207;            // (our names)
const U32 kSoundCannot = 0x208;
const S32 kStringCannotBuild = 0x273a;
const S32 kVolcanoTechnology = 1017;        // its place is shown as a building's

const U32 kEpochLabel = 25;                 // the form's controls (our names)
const U32 kCommandUnitsControl = 29;
const U32 kCancelButton = 244;
const U32 kUnitsControl = 98;               // the combo boxes of Class_0064c3a1
const U32 kPlayersControl = 99;
const S32 kFirstResourceLabel = 6;
const U32 kStateLabel = 13;                 // that the game is paused, or waits
const S32 kFirstWonderLabel = 14;
const S32 kLastWonderLabel = 18;
const U32 kPopulationLabel = 24;
const U32 kLinesControl = 27;               // shows mUnknown1a0
const S32 kFirstChatLine = 101;
const S32 kLastChatLine = 107;
const U32 kClockLabel = 108;
const U32 kDialogLabel = 211;               // what a scenario says
const S32 kFirstSavedGroup = 212;
const S32 kLastSavedGroup = 221;
const U32 kUnitIconBar = 222;
const U32 kDialogPicture = 223;             // and who says it
const S32 kFirstPlayerPicture = 252;        // these go down
const S32 kLastPlayerPicture = 245;
const U32 kPanelBackground = 100;
#ifdef PORT
const S32 kCarbonPanel = 0x377;               // dbgraphics: the panel's look on Mars, whatever the epoch
#endif
const S32 kStringEpochs = 0x75c1;
const S32 kStringPaused = 0x76c1;
const S32 kStringNotPaused = 0x76c2;
const S32 kStringFramesPerSecond = 0x7674;
const S32 kStringWaiting = 0x7796;
#ifdef PORT
#define kStringWonderTime (0x7a32 + (IsConquest() ? 1 : 0))
#else
const S32 kStringWonderTime = 0x7a32;
#endif

// The keys of the hot keys, by their places on the keyboard: DirectInput's codes (these names and those
// below: ours)
enum {
#ifdef PORT
    kKeyW = 0x11, kKeyU = 0x16, kKeyBackslash = 0x2b, kKeyM = 0x32, kKeySlash = 0x35,
#endif
    kKeyEscape = 0x01, kKey1 = 0x02, kKeyTab = 0x0f, kKeyQ = 0x10, kKeyR = 0x13, kKeyY = 0x15, kKeyI = 0x17,
    kKeyLeftBracket = 0x1a, kKeyRightBracket = 0x1b, kKeyReturn = 0x1c, kKeyA = 0x1e, kKeyS = 0x1f, kKeyD = 0x20,
    kKeyF = 0x21, kKeyG = 0x22, kKeyH = 0x23, kKeyGrave = 0x29, kKeyZ = 0x2c, kKeyX = 0x2d, kKeyC = 0x2e,
    kKeyV = 0x2f, kKeyB = 0x30, kKeyN = 0x31, kKeyComma = 0x33, kKeyPeriod = 0x34, kKeySpace = 0x39, kKeyF1 = 0x3b,
    kKeyF2 = 0x3c, kKeyF3 = 0x3d, kKeyF4 = 0x3e, kKeyF5 = 0x3f, kKeyF6 = 0x40, kKeyF10 = 0x44, kKeySubtract = 0x4a, kKeyAdd = 0x4e,
    kKeyF11 = 0x57, kKeyNumpadEnter = 0x9c, kKeyUp = 0xc8, kKeyPageUp = 0xc9, kKeyLeft = 0xcb, kKeyRight = 0xcd,
    kKeyDown = 0xd0, kKeyDelete = 0xd3,
    kKeyControl = 0xe0,             // either of the two, as the next (UIControl::sControlKey)
    kKeyShift = 0xe1,
    kKeyAlt = 0xe2,
    kNoKey = UIHotKey::kNoKey
};

bool DAT_009428ac;                          // a unit is selected: the pictures behind the panels are drawn

// how long a team's wonders have to stand yet, for the sort (its name isn't known)
struct WonderTime_0065051d {
    WonderTime_0065051d(EEPlayer *player, EEVCWonder *wonders, U32 time) : mPlayer(player), mWonders(wonders), mTime(time) {}
    bool operator<(const WonderTime_0065051d &other) const { return mTime < other.mTime; }

    EEPlayer *mPlayer;
    EEVCWonder *mWonders;
    U32 GetTime() const { return mTime; }
    U32 mTime;
};

// Whether units with some of the flags can go into one with others
bool FUN_0062a7b6(U32 selected, U32 flags)
{
    return ((flags & 0x80) == 0x80 && (selected & 0x400) == 0x400)
        || ((flags & 0x100) == 0x100 && (selected & 0x800) == 0x800)
        || ((flags & 0x200) == 0x200 && (selected & 0x1000) == 0x1000)
#ifdef PORT
        || ((flags & 0x10000) == 0x10000 && (selected & 0x1000) == 0x1000)
#endif
        || ((flags & 0x4000) == 0x4000 && (selected & 0x2000) == 0x2000);
}

Class_0064c3a1::Class_0064c3a1(EEUIFMainGame *form)
{
    UWideString name;
    U32 count = 0;

    mUnknown28 = -1;
    mState = 0;
    mForm = form;
    for (S32 i = 0; i < kUnitClassCount - 1; i++) {             // the last one is left out
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];

        if (unitClass != NULL && unitClass->mInGame && unitClass->mClassType != 9 && unitClass->mClassType != 11
            && unitClass->mClassType != 12 && unitClass->mClassType != 20 && unitClass->mField_244
            && unitClass->mIndex != 260 && unitClass->mIndex != 223 && unitClass->mIndex != 310 && unitClass->mIndex != 306
            && unitClass->mIndex != 307 && unitClass->mIndex != 360) {
            U32 place;

            name = (const char *)unitClass->mName;
            for (place = 0; place < count; place++) {
                if (name < mNames[place])
                    break;
            }
            mNames.insert(mNames.begin() + place, name);
            mClasses.insert(mClasses.begin() + place, i);
            count++;
        }
    }
}

void Class_0064c3a1::FUN_0064c561(const GE2DPoint &point)
{
    KEPT x = point.GetX();
    KEPT y = point.GetY();

    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac((S32)x, (S32)y) != NULL) {
        ISEntity *shift;
        ISEntity *control;

        gISKeyboard->GetEntity(kKeyShift, shift);
        gISKeyboard->GetEntity(kKeyControl, control);
        if (mState > 0 && (shift->GetValue() != 0 || control->GetValue() != 0)) {
            switch (mState) {
            case 1: {
                U32 player;
                U32 chosen = mClasses[FUN_0064c866()];

                if (shift->GetValue() == 0
                    && (((UIComboBox *)mForm->GetControl(kPlayersControl))->GetListBox()->GetCurrentSelection(player) == keseOK
                        || ((UIComboBox *)mForm->GetControl(kPlayersControl))->GetListBox()->GetCurrentSelection(player) == 13)) {
                    U32 number = 0;

                    for (U32 i = 0; i <= player; i++) {
                        number++;
                        while (EEWorld::DAT_00918300.GetPlayer(number) == NULL
                               || EEWorld::DAT_00918300.GetPlayer(number) == EEWorld::DAT_00918300.GetOwnPlayer())
                            number++;
                    }
                    player = number;
                } else
                    player = EEWorld::DAT_00918300.GetOwnPlayer()->GetPlayerNumber();
                DAT_0091984c->ProcessLocalUserInput(new EEMHackANewUnit(kUnitClassCount, point, (unsigned char)player), 0xff);
                break;
            }
            }
        }
    }
}

void Class_0064c3a1::FUN_0064c6e0()
{
    ((UIComboBox *)mForm->GetControl(kUnitsControl))->DeleteAllEntries();
    for (U32 i = 0; i < mClasses.size(); i++)
        ((UIComboBox *)mForm->GetControl(kUnitsControl))->AppendLine(mNames[i]);
    ((UIComboBox *)mForm->GetControl(kUnitsControl))->SetCurrentSelection(0);
}

void Class_0064c3a1::FUN_0064c74d()
{
    U32 chosen;

    FUN_005248d4();
    if (((UIComboBox *)mForm->GetControl(kUnitsControl))->GetCurrentSelection(chosen) == keseOK)
        DAT_0091984c->ProcessLocalUserInput(new EEMLoadUnitData(mClasses[chosen], true), 0xff);
}

void Class_0064c3a1::FUN_0064c7a3(const GE2DPoint &mouse)
{
    GE3DPoint location;
    GE2DPoint point;
    RTSTile *tile;
    bool isOnMap;
    bool isInView = DAT_00919470.GetViewRectangle().Contains(mouse);

    if (UIManager::GetLMouseButton()->JustPressed()) {
        if (isInView) {
            isOnMap = FUN_0066326e(mouse, tile, location, true);
            point.SetX(location.GetX());
            point.SetY(location.GetY());
            if (isOnMap)
                FUN_006048ab(point);
        }
    } else if (UIManager::GetLMouseButton()->JustUnpressed()) {
        if (isInView) {
            isOnMap = FUN_0066326e(mouse, tile, location, true);
            point.SetX(location.GetX());
            point.SetY(location.GetY());
            if (isOnMap)
                FUN_0064c561(point);
        }
    }
}

U32 Class_0064c3a1::FUN_0064c866()
{
    U32 chosen = 0;

    switch (mState) {
    case 1:
        ((UIComboBox *)mForm->GetControl(kUnitsControl))->GetListBox()->GetCurrentSelection(chosen);
        break;
    case 2:
        ((UIComboBox *)mForm->GetControl(kPlayersControl))->GetListBox()->GetCurrentSelection(chosen);
        break;
    }
    return chosen;
}

EEUIFMainGame::EEUIFMainGame(UIManager *manager, const UIDbDataForms &data) : UIForm(manager, data, true)
{
    ES_VERIFY_AT(SOURCE, 615, TSScheduler::CreateCriticalSection(this->mErrorCriticalSection) == keseOK);
    mUnknown5e2 = false;
    mUnknown5e3 = false;
    SetHasToolTipShadow(false);
#ifdef PORT
    mIsAtSides = true;
#endif
    mUnknown5de = false;
    mUnknown5c0 = kModeUsual;
    mUnknown5c8 = 0;
    mUnknown5cc = kGroupMain;
    for (U32 group = 0; group < kNumGroups; group++)
        FUN_0064e5fe(group);
    mUnknown4e8 = new Class_0064c3a1(this);
    mUnknown5d0 = 0;
    mUnknown504 = new TMPoll(200, kTimeMilliseconds, false);
    mUnknown504->Start();
    mScroll = new EEAScroll;
    mScroll->mRectangle.Copy(GERectangle(0.0f, 0.0f, (KEPT)DAT_00918ea8.mValues.mGameWindowWidth - 1.0f, (KEPT)DAT_00918ea8.mValues.mGameWindowHeight - 1.0f));
    mClick = new EEAMouseClick;
    mLasso = new EEALasso;
    mBuild = new EEABuild;
    mCalamity = new EEACalamity;
    mUnknown5c4 = -1;
    mUnknown5dc = false;
    mUnknown5dd = false;
    mUnknown5d8 = 0;
    GetEntityGroup(0)->Enable();
    FUN_0064e9ad(1);
    GetEntityGroup(9)->Disable();
    GetEntityGroup(8)->Disable();

    mMouseHandlers[kModeUsual] = FUN_00659656;
    mMouseHandlers[kModeAirport9] = FUN_006589c3;
    mMouseHandlers[kModeAirport8] = FUN_006589d8;
    mMouseHandlers[kModeAirport10] = FUN_006589ae;
    mMouseHandlers[kModeBuild] = FUN_00658c60;
    mMouseHandlers[kModeRallyPoint] = FUN_006597ff;
    mMouseHandlers[kModeUnload] = FUN_006591fc;
    mMouseHandlers[kModeGarrison] = FUN_00658fc2;
    mMouseHandlers[kModeCalamity] = FUN_006594e7;
    mMouseHandlers[kModeWall] = FUN_00658ead;
    mMouseHandlers[kModeGate] = FUN_00658e77;
    mMouseHandlers[kModeAirport12] = FUN_006589ed;
    mMouseHandlers[kModeAirport13] = FUN_00658a02;
    mMouseHandlers[kModeAirport14] = FUN_00658a17;
    mMouseHandlers[kModeAirport15] = FUN_00658a2c;
    mMouseHandlers[kModeCamera] = FUN_006599af;
    mMouseHandlers[kModeHeal] = FUN_00659391;
    mMouseHandlers[kModeCinematic] = FUN_004f43a5;
    mMouseHandlers[kModeFlare] = FUN_00658ee3;
    mMouseHandlers[kModeAttackGround] = FUN_00658a41;
    mKeyboardHandlers[kModeUsual] = FUN_00651420;
    mKeyboardHandlers[kModeAirport9] = FUN_00651420;
    mKeyboardHandlers[kModeAirport8] = FUN_00651420;
    mKeyboardHandlers[kModeAirport10] = FUN_00651420;
    mKeyboardHandlers[kModeBuild] = FUN_00651420;
    mKeyboardHandlers[kModeRallyPoint] = FUN_00651420;
    mKeyboardHandlers[kModeUnload] = FUN_00651420;
    mKeyboardHandlers[kModeGarrison] = FUN_00651420;
    mKeyboardHandlers[kModeCalamity] = FUN_00651420;
    mKeyboardHandlers[kModeWall] = FUN_00651420;
    mKeyboardHandlers[kModeGate] = FUN_00651420;
    mKeyboardHandlers[kModeAirport12] = FUN_00651420;
    mKeyboardHandlers[kModeAirport13] = FUN_00651420;
    mKeyboardHandlers[kModeAirport14] = FUN_00651420;
    mKeyboardHandlers[kModeAirport15] = FUN_00651420;
    mKeyboardHandlers[kModeCamera] = CameraKeyboard;
    mKeyboardHandlers[kModeHeal] = FUN_00651420;
    mKeyboardHandlers[kModeCinematic] = FUN_00659a3b;
    mKeyboardHandlers[kModeFlare] = FUN_00651420;
    mKeyboardHandlers[kModeAttackGround] = FUN_00651420;
#ifdef PORT
    mMouseHandlers[kModeParatroopers] = ParatroopersMouse;
    mMouseHandlers[kModeConvert] = ConvertMouse;
    mKeyboardHandlers[kModeParatroopers] = FUN_00651420;
    mKeyboardHandlers[kModeConvert] = FUN_00651420;
#endif
    mWheelZoom = new EEUIEWheelZoom;
    SetMouseWheelMoveEvent(mWheelZoom);
    mGrabScroll = new EEUIEGrabScroll;
    SetMouseMiddleButtonPressedEvent(mGrabScroll);
    SetMouseMiddleButtonUnpressedEvent(mGrabScroll);

    for (U32 i = 0; i < 10; i++) {
        AddHotKey(kKey1 + i, kNoKey, kNoKey, kNoKey,
                  new EEUIEHKSelectGroup(i, false), NULL, NULL, new EEUIEHKSelectGroup(i, true), 0, false);
        AddHotKey(kKey1 + i, kKeyShift, kNoKey, kNoKey,
                  new EEUIEHKAddSelectionToGroup(i), NULL, NULL, NULL, 0, false);
        AddHotKey(kKey1 + i, kKeyControl, kNoKey, kNoKey,
                  new EEUIEHKCreateGroup(i), NULL, NULL, NULL, 0, false);
        AddHotKey(kKey1 + i, kKeyAlt, kNoKey, kNoKey,
                  new EEUIEHKSelectGroup(i, true), NULL, NULL, NULL, 0, false);
    }
    AddHotKey(kKeyS, kKeyAlt, kNoKey, kNoKey,
              new EEUIEMGUnitBehavior(0), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyD, kKeyAlt, kNoKey, kNoKey,
              new EEUIEMGUnitBehavior(1), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyG, kKeyAlt, kNoKey, kNoKey,
              new EEUIEMGUnitBehavior(2), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyA, kKeyAlt, kNoKey, kNoKey,
              new EEUIEMGUnitBehavior(5), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyB, kNoKey, kNoKey, kNoKey,
              new EEUIESelectClosestAircraft(0), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyA, kNoKey, kNoKey, kNoKey,
              new EEUIESelectClosestAircraft(1), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF, kNoKey, kNoKey, kNoKey,
              new EEUIESelectClosestAircraft(2), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyD, kNoKey, kNoKey, kNoKey,
              new EEUIESelectClosestAircraft(3), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyPageUp, kNoKey, kNoKey, kNoKey,
              new EEUIEMGShowPreviousMessages, NULL, NULL, NULL, 0, true);
    AddHotKey(kKeyB, kKeyShift, kNoKey, kNoKey,
              new EEUIESelectClosestAircraft(0), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyA, kKeyShift, kNoKey, kNoKey,
              new EEUIESelectClosestAircraft(1), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF, kKeyShift, kNoKey, kNoKey,
              new EEUIESelectClosestAircraft(2), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyD, kKeyShift, kNoKey, kNoKey,
              new EEUIESelectClosestAircraft(3), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyUp, kNoKey, kNoKey, kNoKey,
              NULL, new EEUIEKeyboardScroll(0), NULL, NULL, 0, true);
    AddHotKey(kKeyDown, kNoKey, kNoKey, kNoKey,
              NULL, new EEUIEKeyboardScroll(1), NULL, NULL, 0, true);
    AddHotKey(kKeyLeft, kNoKey, kNoKey, kNoKey,
              NULL, new EEUIEKeyboardScroll(2), NULL, NULL, 0, true);
    AddHotKey(kKeyRight, kNoKey, kNoKey, kNoKey,
              NULL, new EEUIEKeyboardScroll(3), NULL, NULL, 0, true);
    AddHotKey(kKeyShift, kNoKey, kNoKey, kNoKey,
              new EEUIEMGEnterShiftMode, NULL, new EEUIEMGExitShiftMode, NULL, 0, true);
    AddHotKey(kKeyDelete, kNoKey, kNoKey, kNoKey,
              new EEUIEMGKillUnits(false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyDelete, kKeyShift, kNoKey, kNoKey,
              new EEUIEMGKillUnits(true), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyAdd, kNoKey, kNoKey, kNoKey,
              new EEUIEMGChangeGameSpeed(true), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeySubtract, kNoKey, kNoKey, kNoKey,
              new EEUIEMGChangeGameSpeed(false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyEscape, kNoKey, kNoKey, kNoKey,
              new EEUIEMGCancelUpdateState, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyReturn, kNoKey, kNoKey, kNoKey,
              new EEUIEMGDisplayChat, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyNumpadEnter, kNoKey, kNoKey, kNoKey,
              new EEUIEMGDisplayChat, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyRightBracket, kNoKey, kNoKey, kNoKey,
              NULL, new EEUIEHotKeyZoom(0), NULL, NULL, 0, true);
    AddHotKey(kKeyLeftBracket, kNoKey, kNoKey, kNoKey,
              NULL, new EEUIEHotKeyZoom(1), NULL, NULL, 0, true);
    AddHotKey(kKeyComma, kNoKey, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0, false, true), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyComma, kKeyShift, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0, false, true), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyGrave, kNoKey, kNoKey, kNoKey,
              new EEUIEDisableMouseMove, new EEUIERotateCamera, new EEUIEEnableMouseMove, NULL, 0, true);
    AddHotKey(kKeyPeriod, kNoKey, kNoKey, kNoKey,
              new EEUIEMGFollowUnit(false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyA, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x36, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyB, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x22, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyC, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x3f, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyD, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x24, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF, kKeyAlt, kNoKey, kNoKey,
              new EEUIEMGFlareMode, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x44, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyG, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x34, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyH, kNoKey, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x23, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyI, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x43, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyN, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x2b, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyQ, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x42, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyR, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x45, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyS, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x40, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyV, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x41, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyX, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x24a, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyY, kKeyControl, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x27, false, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyZ, kKeyControl, kKeyAlt, kNoKey,
              new EEUIEMGAttackPlayer(0, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyZ, kKeyControl, kKeyShift, kNoKey,
              new EEUIEMGAttackPlayer(0, true), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyTab, kNoKey, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x20, true, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyTab, kKeyShift, kNoKey, kNoKey,
              new EEUIEHKUnitSelection(0x20, true, false), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeySpace, kNoKey, kNoKey, kNoKey,
              new EEUIEHKPlayerEvent, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF1, kNoKey, kNoKey, kNoKey,
              new EEUIEMGEnterScenarioEditor, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF2, kNoKey, kNoKey, kNoKey,
              new EEUIEMGTogglePerspective, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF3, kNoKey, kNoKey, kNoKey,
              new EEUIEMGPauseGame, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF4, kNoKey, kNoKey, kNoKey,
              new EEUIEMGInGameLoadAndSave(0), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF4, kKeyShift, kNoKey, kNoKey,
              new EEUIEMGInGameLoadAndSave(1), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF4, kKeyControl, kNoKey, kNoKey,
              new EEUIEMGInGameLoadAndSave(2), NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF5, kNoKey, kNoKey, kNoKey,
              new EEUIEMGToggleShowHiddenUnits, NULL, NULL, NULL, 0, false);
    AddHotKey(kKeyF10, kNoKey, kNoKey, kNoKey,
              NULL, NULL, new EEUIEMGDisplayOptions, NULL, 0, false);
    AddHotKey(kKeyF11, kNoKey, kNoKey, kNoKey,
              new EEUIEMGToggleGameClock, NULL, NULL, NULL, 0, false);
#ifdef PORT
    if (IsConquest()) {                         // aoc:00662e73
        static const struct { S32 mKey; U32 mUnitClass; } kBuildings[] = {
            { kKeyBackslash, kMissileBaseOfPower }, { kKeySlash, kPriestTower }, { kKeyM, kMarket }, { kKeyU, kUniversity },
            { kKeyZ, kHospital }, { kKeyD, kSpaceDock }         // with the docks that Empire Earth has there
        };

        for (const auto &building : kBuildings)
            AddHotKey(building.mKey, kKeyControl, kNoKey, kNoKey,
                      new EEUIEHKUnitSelection(building.mUnitClass, false, false), NULL, NULL, NULL, 0, false);
        for (S32 modifier : { kNoKey, kKeyShift }) {
            AddHotKey(kKeyS, modifier, kNoKey, kNoKey,
                      new EEUIESelectClosestAircraft(kAircraftSpaceFighter), NULL, NULL, NULL, 0, false);
            AddHotKey(kKeyW, modifier, kNoKey, kNoKey,
                      new EEUIESelectClosestAircraft(kAircraftPlanetaryFighter), NULL, NULL, NULL, 0, false);
        }
    }
    if (gLook.mHasComforts || IsConquest()) {   // the expansion has these two itself
        AddHotKey(kKeyTab, kKeyControl, kNoKey, kNoKey, new ComfortSelectIdle(true), NULL, NULL, NULL, 0, false);
        AddHotKey(kKeyComma, kKeyControl, kNoKey, kNoKey, new ComfortSelectIdle(false), NULL, NULL, NULL, 0, false);
    }
    if (gLook.mHasComforts)
        AddHotKey(kKeyF6, kNoKey, kNoKey, kNoKey, new ComfortNextBars, NULL, NULL, NULL, 0, false);
#endif
    FUN_0064fbb3(0);
    mUnknown5e0 = false;
    mUnknown5df = true;
}

EEUIFMainGame::~EEUIFMainGame()
{
    mGrabScroll->Dereference();
    mWheelZoom->Dereference();
    mScroll->Dereference();
    mClick->Dereference();
    mLasso->Dereference();
    TSScheduler::DestroyCriticalSection(mErrorCriticalSection);
    for (S32 group = 0; group < kNumGroups; group++)
        delete mGroups[group];
    delete mUnknown504;
    mBuild->Dereference();
    mCalamity->Dereference();
    delete mUnknown4e8;
    SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
}

#ifdef PORT
void EEUIFMainGame::FollowSize()
{
    mScroll->mRectangle.Copy(GERectangle(0.0f, 0.0f, (float)DAT_009197a4->GetWidth() - 1.0f,
                                         (float)DAT_009197a4->GetHeight() - 1.0f));
    mUnknown5df = true;                         // the selected unit's numbers and pictures are to be shown anew
}
#endif

void EEUIFMainGame::Activate()
{
    UWideString unused;

    gMouse->mUnknowna4 = false;
    mScroll->mRectangle.Copy(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth() - 1.0f,
                                         (KEPT)DAT_009197a4->GetHeight() - 1.0f));
    UIForm::Activate();
    if (!EEWorld::DAT_00918300.mUnknownba2 && DAT_0091984c->GetIsGamePaused() == true && DAT_0091984c->IsServer() == true) {
        dynamic_cast<EEServer *>(DAT_0091984c)->UnpauseGame();
        gUserInterfaceThread->FUN_00661c5e(false);
    }
    mUnknown5de = false;
    FUN_00650480();
}

void EEUIFMainGame::FUN_0064dd8d(const GEColor &color, const UWideString &name, const UWideString &text, U32 time)
{
    UWideString rest;
    UWideString shownName(name);
    U32 count = text.GetLength();
    S32 i = kLastChatLine - 1;
    bool isHidden;

    if (((EEUICChatLine *)GetControl(kLastChatLine))->GetIsFree()) {
        for (; i >= kFirstChatLine; i--) {
            isHidden = ((EEUICChatLine *)GetControl(i))->GetIsFree();
            if (!isHidden) {
                count = ((EEUICChatLine *)GetControl(i + 1))->FUN_006410d8(color, name, text, time);
                break;
            }
        }
        if (isHidden == true)
            count = ((EEUICChatLine *)GetControl(kFirstChatLine))->FUN_006410d8(color, name, text, time);
    } else {
        for (; i >= kFirstChatLine; i--) {
            isHidden = ((EEUICChatLine *)GetControl(i))->GetIsFree();
            if (isHidden == true) {
                for (; i < kLastChatLine; i++)
                    ((EEUICChatLine *)GetControl(i))->FUN_00640eb8((EEUICChatLine *)GetControl(i + 1));
                break;
            }
        }
        if (!isHidden) {
            for (i = kFirstChatLine; i < kLastChatLine; i++)
                ((EEUICChatLine *)GetControl(i))->FUN_00640eb8((EEUICChatLine *)GetControl(i + 1));
        }
        count = ((EEUICChatLine *)GetControl(i))->FUN_006410d8(color, name, text, time);
    }
    if (count < text.GetLength()) {
        const unsigned char *start = _mbsninc((const unsigned char *)(const char *)text, count);

        if (_mbsnbcmp(start, (const unsigned char *)"\n", 1) == 0)
            start = _mbsinc(start);
        rest = (const char *)start;
        shownName = "";
        FUN_0064dd8d(color, shownName, rest, time);
    }
}

void EEUIFMainGame::FUN_0064df0a(const GE2DPoint &point, S32 direction)
{
    mBuild->FUN_004018c7(point, direction);
}

void EEUIFMainGame::FUN_0064df20(const GE2DPoint &start, const GE2DPoint &end)
{
    mBuild->FUN_00401934(start, end);
}

void EEUIFMainGame::FUN_0064df36(bool isShown)
{
    EEGraphicObject *old = EEGraphicObject::FUN_00406a4f(mUnknown5c4);
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    U32 id = 103;
    U32 i;

    if (player != NULL && player->mTechTree != NULL && (!isShown || GetManager()->IsFormVisible(this))) {
        mUnknown5c4 = EEWorld::DAT_00918300.GetOwnPlayer()->mTechTree->GetUnknown4f4();
#ifdef PORT
        if (EEWorld::DAT_00918300.mUsesCarbon)
            mUnknown5c4 = kCarbonPanel;
#endif

        EEGraphicObject *graphic = EEGraphicObject::FUN_00406a4f(mUnknown5c4);

        if (graphic != NULL) {
            graphic->FUN_004d29bc();
            if (old != NULL)
                old->FUN_004d343b();
        }
        for (i = 0; i < 4; i++) {
            ((UIBitmapBackground *)GetBackgroundByID(id))->SetBitmapTexture(graphic->mTextures[8]);
            id++;
        }
        ((UIBitmapBackground *)GetBackgroundByID(kPanelBackground))->SetBitmapTexture(graphic->mTextures[8]);
        for (i = 0; i < 18; i++) {
            ((UIBitmapBackground *)GetBackgroundByID(id))->SetBitmapTexture(graphic->mTextures[4]);
            id++;
        }
        if (GetManager()->GetCurrentForm() == this) {
            SetAllControlsDirty();
            GetManager()->AddDirtyRectangle(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(),
                                                        (KEPT)DAT_009197a4->GetHeight()), this);
        }
    } else {
        if (old != NULL)
            old->FUN_004d343b();
        mUnknown5c4 = -1;
    }
}

void EEUIFMainGame::FUN_0064e0a8(const UWideString &epoch)
{
    UITextLabel *label = (UITextLabel *)GetControl(kEpochLabel);

    if (label != NULL)
        label->SetText(epoch);
}

void EEUIFMainGame::Close()
{
    FUN_0064fcfb();
    if (gGraphicsThread != NULL) {
        gGraphicsThread->FUN_005103c5();
        gGraphicsThread->FUN_00510479(DAT_00943304);
    }
    FUN_0064df36(false);
    gSoundManager->SetLatency(200);
    UIForm::Close();
}

void EEUIFMainGame::Deactivate()
{
    gMouse->mUnknowna4 = false;
    gMouse->mIsInShiftMode = false;
    gMouse->mPointer = kPointerUsual;
    gMouse->FUN_0053a0ce(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight()));
    mUnknown5de = true;
    FUN_0064fc01(kModeUsual);
    UIForm::Deactivate();
}

S32 EEUIFMainGame::CopyData()
{
    GERectangle view = DAT_00919470.GetViewRectangle();

    mErrorCriticalSection->Enter();
    if (EEWorld::DAT_00918300.GetOwnPlayer() != NULL
        && ((EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection != NULL
             && EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_004039d7() != NULL)
            || EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown9dc != NULL))
        DAT_009428ac = true;
    else
        DAT_009428ac = false;
    if (mUnknown5dd) {
        for (U32 line = 0; line < 36; line++) {
            UIListBoxUWideString *lines = (UIListBoxUWideString *)GetControl(kLinesControl);

            lines->GetLine(line) = mUnknown1a0[line];
            lines->SetDirty(true);
        }
        mUnknown5dd = false;
    }
    mErrorCriticalSection->Leave();
    if (GetManager()->GetCurrentForm() != this) {
        view.SetRight(view.GetRight() - 1.0f);
        view.SetBottom(view.GetBottom() - 1.0f);
        GetManager()->AddDirtyRectangle(view, this);
    }

    U32 rounds = mUnknown504->Poll();

    if (rounds > 0) {
        mUnknown5d0 += rounds;
        FUN_0064fd4e();
    }
    if (mUnknown5df) {
        mGroups[mUnknown5cc]->Slot10();
        mGroups[mUnknown5cc]->Slot04();
        mUnknown5df = false;
    } else if (mGroups[mUnknown5cc]->Slot14() == true || rounds > 0)
        mGroups[mUnknown5cc]->Slot04();
    if (!GetIsMouseCaptured() && mUnknown5c0 != kModeCinematic)
        mScroll->FUN_004051a0(gMouse->mPosition);

    switch (mUnknown5c0) {
    case kModeGate: {
        S32 x;
        S32 y;
        RTSTile *tile;
        EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->mPosition, false);

        if (unit != NULL && unit->mClass->mIsInSet9) {
            x = unit->mTileX;
            y = unit->mTileY;
        } else
            FUN_0066322b(gMouse->mPosition, tile, x, y, true);
        if (unit != NULL)
            unit->FUN_004fcad3();

        U32 direction = mGate.mDirection;

        U2DPoint<S32> place;

        place.SetX(x);
        place.SetY(y);
        if (FUN_00603069(place, direction)) {
            FUN_005f47f4(0.0f, mGate.mClass, EEWorld::DAT_00918300.GetPlayer(mGate.mPlayer));
            FUN_005f5224(gMouse->mPosition, (S32 &)direction);
            mGate.mDirection = direction;
        } else {
            EEWorld::DAT_00918300.mUnknownb18->Enter();
            EEWorld::DAT_00918300.FUN_0052e1ad();
            EEWorld::DAT_00918300.mUnknownb18->Leave();
        }
        break;
    }
    case kModeWall: {
        std::vector<U2DPoint<S32> > tiles;
        std::vector<GE2DPoint> points;
        GE2DPoint point;
        RTSTile *tile;
        S32 x;
        S32 y;

        FUN_0066322b(gMouse->mPosition, tile, x, y, true);
        point.SetX(x);
        point.SetY(y);
        if (mWall.mState == EEUIBuildWall::kAwaitsStart) {
            point.SetX(point.GetX() + 0.5f);
            point.SetY(point.GetY() + 0.5f);
            tiles.clear();
            tiles.push_back(U2DPoint<S32>(point));
            EEWorld::DAT_00918300.mUnknownb18->Enter();
            FUN_00629d75(tiles, mWall.mTechnology, mWall.mPlayer);
            EEWorld::DAT_00918300.mUnknownb18->Leave();
        }
        if (mWall.mState == EEUIBuildWall::kAwaitsEnd) {
            point.SetX(point.GetX() + 0.5f);
            point.SetY(point.GetY() + 0.5f);
            tiles.clear();
            mWall.mStart.InterpolateTo(point, 1.0f, points);
            for (U32 i = 0; i < points.size(); i++)
                tiles.push_back(U2DPoint<S32>(points[i]));
            EEWorld::DAT_00918300.mUnknownb18->Enter();
            FUN_00629d75(tiles, mWall.mTechnology, mWall.mPlayer);
            EEWorld::DAT_00918300.mUnknownb18->Leave();
        }
        break;
    }
    case kModeCalamity:
        FUN_005f4dda(gMouse->mPosition);
        break;
    default:
        FUN_005f4dda(gMouse->mPosition);
        break;
    }
    SPEND(24, EEWorld::DAT_00918300.mUnknown9c0.size());
    return UIForm::CopyData();
}

void EEUIFMainGame::FUN_0064e5fe(U32 group)
{
    switch (group) {
    case kGroupMain:
        mGroups[kGroupMain] = new EEUIFMGMainGroup(this);
        break;
    case kGroupStatistics:
        mGroups[kGroupStatistics] = new EEUIFMGGStatistics(this);
        break;
    case kGroupChat:
        mGroups[kGroupChat] = new EEUIFMGGChat(this);
        break;
    case kGroupDiplomacy:
        mGroups[kGroupDiplomacy] = new EEUIFMGGDiplomacy(this);
        break;
    case kGroupOptions:
        mGroups[kGroupOptions] = new EEUIFMGGOptions(this);
        break;
    case kGroupCivBuilder:
        mGroups[kGroupCivBuilder] = new EEUIFMGGCivBuilder(this);
        break;
    }
}

void EEUIFMainGame::FUN_0064e6ea(const GEColor &color, const UWideString &name, const UWideString &text, U32 time, U32)
{
    if (GetControl(kLastChatLine) != NULL)
        FUN_0064dd8d(color, name, text, time);
}

void EEUIFMainGame::FUN_0064e711(const EESMDialogMessage *message)
{
    UITLScrolling *label = (UITLScrolling *)GetControl(kDialogLabel);
    UIBitmap *picture = (UIBitmap *)GetControl(kDialogPicture);
    U32 instance;

    if (label != NULL) {
        label->SetText(message->mText);
        label->SetDisplayMode(kDisplayShown);
        if (picture != NULL) {
            EEButtonObject *button = NULL;

            if (EEUnitClass::DAT_009418a0[message->mUnknown30] != NULL)
                button = EEWorld::DAT_00918300.GetOwnPlayer()->GetUpgrade(message->mUnknown30)->mButton;
            if (button != NULL) {
                GEBitmap *bitmap = new GEBitmap;

                button->FUN_004cff8b(bitmap, &picture->GetRectangle(), picture->GetScreenIndex());
                picture->SetBitmap(bitmap);
                picture->SetDisplayMode(kDisplayShown);
                picture->SetBgOpacity(picture->GetBgOpacity());
                bitmap->Dereference();
            } else
                picture->SetDisplayMode(kDisplayHidden);
        }

        U32 sample;

        {
            UString directory("Sounds\\");

            FUN_00534d85(directory + UString(message->mSound), 0x31, &sample, &instance, true);
        }
        if (instance != -1)
            label->ScrollText(gSoundManager->GetTotalPlayTimeInMilli(sample) + 300, message->mUnknown34);
        else
            label->ScrollText(message->mUnknown34, 0);
        FUN_0064fb04(URound(label->GetRectangle().GetHeight() + 5.0f));
    } else
        FUN_0064fcfb();
}

S32 EEUIFMainGame::DrawPolygons()
{
    if (gUIManager->mUnknown12c->mUnknown5c0 != kModeCinematic) {
        GetBackgroundByID(116)->DrawBackground(GetBackgroundByID(116)->GetRectangle());
        GetBackgroundByID(115)->DrawBackground(GetBackgroundByID(115)->GetRectangle());
        GetBackgroundByID(114)->DrawBackground(GetBackgroundByID(114)->GetRectangle());
        if (DAT_009428ac) {
            GetBackgroundByID(111)->DrawBackground(GetBackgroundByID(111)->GetRectangle());
            GetBackgroundByID(112)->DrawBackground(GetBackgroundByID(112)->GetRectangle());
            GetBackgroundByID(113)->DrawBackground(GetBackgroundByID(113)->GetRectangle());
        }
    }
    return UIForm::DrawPolygons();
}

void EEUIFMainGame::FUN_0064e9ad(U32 group)
{
    if (mUnknown5dc)
        GetEntityGroup(mUnknown5c8)->Disable();
    GetEntityGroup(group)->Enable();
    mUnknown5dc = true;
    mUnknown5c8 = group;
    mGroups[mUnknown5cc]->Slot0c();
    FUN_0064fc01(kModeUsual);
    GetManager()->AddDirtyRectangle(GERectangle(0.0f, DAT_00919470.GetViewRectangle().GetBottom(),
                                                (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight()), this);
    SetAllControlsDirty();
}

void EEUIFMainGame::FUN_0064ea61()
{
    for (U32 id = 103; id < 125; id++) {
        if (id != 100 && id != 107 && id != 111 && id != 112 && id != 113)
            GetBackgroundByID(id)->SetVisibility(true);
    }
    GetBackgroundByID(101)->SetVisibility(true);
    GetBackgroundByID(144)->SetVisibility(true);
    GetBackgroundByID(143)->SetVisibility(true);
    GetBackgroundByID(145)->SetVisibility(true);
    for (S32 group = 0; group < 2; group++)
        GetEntityGroup(group)->Enable();
    GetManager()->RedrawAll();
}

void EEUIFMainGame::FUN_0064eb02(bool isPaused)
{
    UWideString text;
    UITextLabel *label = (UITextLabel *)GetControl(kStateLabel);

    if (isPaused)
        gResource->GetString(kStringPaused, text);
    else
        gResource->GetString(kStringNotPaused, text);
    label->SetText(text);
    label->SetDisplayMode(kDisplayShown);
}

S32 EEUIFMainGame::FUN_0064eb64(EEUnit *unit, U32 flags, bool)
{
    S32 pointer = kPointerUsual;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEPlayer *owner = unit->GetPlayer();
    EESelectedGroup *selection = player->mPredictedSelection;
    U32 count = selection->FUN_0055d82a();
    bool isArmed = false;
    bool canAttack = false;
    bool isTargetArmed = false;

    for (U32 i = 0; i < count; i++) {
        EEUnit *attacker = selection->FUN_0055d81b(i);

        if (attacker->mClass->mUnknown4dc == 0x10 && attacker->mUpgrade->mAttack > 0.0f) {
            if (unit->mUpgrade->mAttack > 0.0f)
                isTargetArmed = true;
            isArmed = true;
            if (!canAttack)
                canAttack = attacker->mComplexUnit->mUnknown340;
        }
    }
    if (isArmed && owner != player && player->mIsEnemy[owner->mPlayerNumber] != 0 && flags != 0 && flags != 8) {
        if (canAttack)
            pointer = kPointerAttack;
        else
            pointer = isTargetArmed ? kPointerCantAttack : kPointerUsual;
    }
    return pointer;
}

S32 EEUIFMainGame::FUN_0064ec5f(EEUnit *unit, U32 flags, U32 selected, bool isHidden)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEPlayer *owner = unit->GetPlayer();
    S32 pointer = kPointerUsual;
    EESelectedGroup *selection = player->mPredictedSelection;
    U32 count = selection->FUN_0055d82a();

    if (EEUUGetIsUnitClassTargetable(unit->mClass)) {
        EEComplexUnit *carrier = selection->FUN_005f65b7(1);

        if (carrier->FUN_00616255(unit, unit->GetTileX(), unit->GetTileY(), false, false))
            pointer = kPointerLoad;
        else if (owner == player) {
#ifdef PORT
            if (((IsConquest() ? (flags & 0x10) != 0 : flags == 0x10) || unit->mClass->mIndex == kMissileBase
                 || unit->mClass->mIndex == kUnitAirport || unit->mClass->mUnknown61e
                 || (IsConquest() && (unit->mClass->mIndex == kMissileBaseOfPower || unit->mClass->mIndex == kTeleporter)))
#else
            if ((flags == 0x10 || unit->mClass->mIndex == 67 || unit->mClass->mIndex == kUnitAirport
                 || unit->mClass->mUnknown61e)
#endif
                && (isHidden || (unit->mHitPoints > 0 && unit->mHitPoints < unit->mUpgrade->GetHitPoints())))
                pointer = kPointerRepair;
            else if (FUN_0062a7b6(selected, flags) && unit->mLink != NULL && unit->mComplexUnit->mUnknown340) {
                if (unit->mClass->mClassType == kClassFortress && unit->mHitPoints != unit->mUpgrade->GetHitPoints())
                    pointer = kPointerRepair;
                else
                    pointer = kPointerGarrison;
            }
        } else if (player->mIsEnemy[owner->mPlayerNumber] != 0 && unit->mHitPoints > 0) {
            for (U32 i = 0; i < count; i++) {
                EEUnit *attacker = selection->FUN_0055d81b(i);

                if (attacker->mClass->mUnknown4dc & 1) {
                    if (attacker->GetComplexUnit()->FUN_004c02a3(unit->GetClass()))
                        pointer = kPointerAttack;
                    break;
                }
            }
        }
    }
    return pointer;
}

// The pointer for an enemy: whether one of the selected units can do damage to it, and is far enough away
static inline KEPT GetMinRange(EEUnitClass *c) { return c->GetMinRange(); }
static S32 FUN_0064ee0f(EEUnit *unit, U32 flags, bool isHidden)
{
    S32 pointer = kPointerUsual;
    GE3DPoint center;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    GE3DPoint from;
    GE3DPoint location;
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    U32 count = selection->FUN_0055d82a();
    bool canAttack = false;
    bool isArmed = false;
    bool isFarEnough = false;

    if (flags == 8 || (!isHidden && unit->mHitPoints <= 0))
        return pointer;
    if (unit->mComplexUnit != NULL && unit->FUN_006178fb()->mModel != NULL) {
        center = unit->FUN_006178fb()->mAttackPoint;
        center.SetX(center.GetX() * upgrade->mField_e8);
        center.SetY(center.GetY() * upgrade->mField_e8);
        center.SetZ(center.GetZ() * upgrade->mField_e8);
        unit->mComplexUnit->mModel.GetLocation().Apply(center, location);
    } else {
        location.SetX(unit->mTileX + 0.5f);
        location.SetY(unit->mTileY + 0.5f);
        location.SetZ(unit->mTile->mHeight);
    }
    for (U32 i = 0; i < count && !(canAttack && isFarEnough); i++) {
        EEUnit *attacker = selection->FUN_0055d81b(i);

#ifdef PORT
        bool isOfPower = IsConquest() && attacker->mClass->mIndex == kMissileBaseOfPower;   // it has its own missile

        if (attacker->mLink == NULL || (attacker->mComplexUnit->FUN_0042e347() != 0 && !isOfPower)) {
#else
        if (attacker->mLink == NULL || attacker->mComplexUnit->FUN_0042e347() != 0) {
#endif
#ifdef PORT
            if (attacker->mClass->HoldsPlanes()) {
#else
            if (attacker->mClass->mIndex == kUnitAirport || attacker->mClass->mIndex == 126
                || attacker->mClass->mIndex == 127) {
#endif
                U32 passengerCount = attacker->mComplexUnit->FUN_0042e347();

                for (U32 j = 0; j < passengerCount; j++) {
                    EEComplexUnit *passenger = attacker->mComplexUnit->GetPassenger(j);

                    if (passenger->FUN_004c02a3(unit->mClass)) {
                        canAttack = true;
                        if (passenger->mUpgrade->mAttack > 0.0f)
                            isArmed = true;
                        passenger->mModel.GetLocation().GetPosition(from);
                        if (!(from.DistanceToSquared(location)
                              < GetMinRange(passenger->mClass) * GetMinRange(passenger->mClass)))
                            isFarEnough = true;
                    }
                }
            }
#ifdef PORT
        } else if (attacker->mComplexUnit->FUN_004c02a3(unit->mClass) || isOfPower) {
#else
        } else if (attacker->mComplexUnit->FUN_004c02a3(unit->mClass)) {
#endif
            canAttack = true;
            if (attacker->mUpgrade->mAttack > 0.0f)
                isArmed = true;
            if (attacker->mComplexUnit != NULL) {
                attacker->mComplexUnit->mModel.GetLocation().GetPosition(from);
                if (!(from.DistanceToSquared(location)
                      < GetMinRange(attacker->mClass) * GetMinRange(attacker->mClass)))
                    isFarEnough = true;
            }
        }
    }
    if (canAttack)
        pointer = isFarEnough ? kPointerAttack : kPointerTooClose;
    else if (isArmed == true)
        pointer = kPointerCantAttack;
    else
        pointer = kPointerUsual;
    return pointer;
}

S32 EEUIFMainGame::FUN_0064f128(EEUnit *unit, U32 flags, U32 selected, bool isHidden)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEPlayer *owner = unit->GetPlayer();
    S32 pointer = kPointerUsual;

    if (EEUUGetIsUnitClassTargetable(unit->mClass)) {
        if (owner == player) {
            if (FUN_0062a7b6(selected, flags) && unit->mLink != NULL && unit->mComplexUnit->mUnknown340)
                pointer = kPointerGarrison;
            else if (flags == 0x20)
                pointer = kPointer20;
        } else if (player->mIsEnemy[owner->mPlayerNumber] != 0) {
            pointer = FUN_0064ee0f(unit, flags, isHidden);
            if (pointer == kPointerAttack && isHidden && (selected & 0x8000) == 0x8000)
                pointer = kPointerAttackGround;
        }
    }
    return pointer;
}

S32 EEUIFMainGame::FUN_0064f1e0(EEUnit *unit, U32, bool)
{
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    S32 pointer = kPointerUsual;

    if (EEUUGetIsUnitClassTargetable(unit->mClass)) {
        EEComplexUnit *carrier = selection->FUN_005f65b7(0x40);

        if (carrier->FUN_00616255(unit, unit->GetTileX(), unit->GetTileY(), false, false))
            pointer = kPointerLoad;
    }
    return pointer;
}

S32 EEUIFMainGame::FUN_0064f232(EEUnit *unit, U32 flags, U32 selected, bool isHidden)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEComplexUnit *target = unit->mComplexUnit;
    EEComplexUnit *priest = player->mPredictedSelection->FUN_004039d7();
    EEUCBasicPriest *priestClass = dynamic_cast<EEUCBasicPriest *>(priest->GetClass());
    S32 pointer = kPointerUsual;
    bool isTargetable = EEUUGetIsUnitClassTargetable(unit->mClass);
    bool isPossible = false;
    bool canConvert = false;

    if (isTargetable) {
        EEPlayer *owner = unit->GetPlayer();

        if (owner == player || player->mIsEnemy[owner->mPlayerNumber] == 0) {
            if (FUN_00630e07(priest, target))
                pointer = kPointerHeal;
            if (owner == player && FUN_0062a7b6(selected, flags) && unit->mLink != NULL
                && unit->mComplexUnit->mUnknown340)
                pointer = kPointerGarrison;
        } else if (target != NULL) {
            for (U32 i = 0; i < player->mPredictedSelection->FUN_0055d82a(); i++) {
                if (canConvert || isPossible)
                    break;
                priest = player->mPredictedSelection->FUN_0055d81b(i);
#ifdef PORT
                if (IsCrusader(priest->mClass))         // only their button converts
                    continue;
#endif
                priestClass = dynamic_cast<EEUCBasicPriest *>(priest->GetClass());
#ifdef PORT
                if (priest->GetClass()->CanConvert(priest, target, &isPossible))
#else
                if (priestClass != NULL && priestClass->FUN_00600381(priest, target, &isPossible))
#endif
                    canConvert = true;
                else
                    canConvert = false;
            }
            if (canConvert)
                pointer = kPointerConvert;
            else if (isPossible)
                pointer = kPointerConvertNot;
            else
                pointer = FUN_0064ee0f(unit, flags, isHidden);
        }
    }
    return pointer;
}

bool EEUIFMainGame::FUN_0064edc6(const GE2DPoint &mouse)
{
    bool isInView = true;

    if (mUnknown4d4 != NULL && mUnknown4d4->GetIsVisible())
        isInView = !mUnknown4d4->GetRectangle().Contains(mouse);
    if (DAT_00919470.GetViewRectangle().Contains(mouse) && isInView)
        return true;
    return false;
}

void EEUIFMainGame::FUN_0064f3c7(const UWideString &text, S32 line)
{
    mErrorCriticalSection->Enter();
    mUnknown1a0[line] = text;
    mUnknown5dd = true;
    mErrorCriticalSection->Leave();
}

void EEUIFMainGame::Open()
{
    UWideString text;

    gSoundManager->SetLatency(100);
    gSoundManager->SetMasterVolume(DAT_00918ea8.mValues.mSoundVolume);
    gMouse->SetPosition(GE2DPoint((KEPT)(DAT_009197a4->GetWidth() / 2), (KEPT)(DAT_009197a4->GetHeight() / 2)));
    UIForm::Open();
    text = "";
    for (S32 line = 0; line < 36; line++)
        ((UIListBoxUWideString *)GetControl(kLinesControl))->AppendLine(text);

    EEUIEMGCancelUIMode *cancel = new EEUIEMGCancelUIMode;

    GetControl(kCancelButton)->SetTriggerEvent(kTriggerButtonUp, cancel);
    GetControl(kCancelButton)->SetTriggerEvent(kTriggerRightButtonUp, cancel);
    cancel->Dereference();
    FUN_00667a8a(mUnknown5e3);
    EEUISCIFormManager::FUN_005d6904()->FUN_005d6cfe(mUnknown5e2);
    mUnknown4e8->FUN_0064c6e0();
    ((EEUIFMGMainGroup *)mGroups[kGroupMain])->FUN_0065191b(this);
    FUN_0064df36(false);
    FUN_005248d4();
    GetControl(26)->SetDisplayMode(kDisplayShown);
    mUnknown5cc = kGroupMain;
    FUN_0064e9ad(1);
    GetEntityGroup(3)->Enable();
    FUN_005248d4();
    if (EEWorld::DAT_00918300.GetOwnPlayer() != NULL && EEWorld::DAT_00918300.GetOwnPlayer()->mTechTree != NULL)
        gResource->GetString(EEWorld::DAT_00918300.GetOwnPlayer()->mTechTree->GetCurrentEpoch() + kStringEpochs, text);
    else
        text = "";
    FUN_0064e0a8(text);
    ((EEUIFMGMainGroup *)mGroups[kGroupMain])->mUnknown1c = 0;
    mUnknown4d4 = GetBackgroundByID(kPanelBackground);
    EERenderObject::FUN_00504daf();
    gGraphicsThread->FUN_004ffda7(0);
    gUIManager->mUnknown12c->GetEntityGroup(9)->Disable();
    gUIManager->mUnknown12c->GetBackgroundByID(151)->SetVisibility(false);
    gUIManager->mUnknown12c->GetEntityGroup(8)->Disable();
    gUIManager->mUnknown12c->GetBackgroundByID(152)->SetVisibility(false);
    SPEND(14, EEWorld::DAT_00918300.mUnknown9c0.size());
}

void EEUIFMainGame::FUN_0064f67d()
{
    UITLScrolling *label = (UITLScrolling *)GetControl(kDialogLabel);

    if (label != NULL && label->GetDisplayMode() == kDisplayShown)
        label->PauseScrolling();
}

S32 EEUIFMainGame::FUN_0064f69a(U32 major, U32 minor, FSFile &file)
{
    S32 error = keseOK;

    if (major > 1 || (major == 0 && minor >= 210)) {
        error = file.Read(mUnknown5e2);
        if (error == keseOK)
            error = file.Read(mUnknown5e3);
    }
    return error;
}

S32 EEUIFMainGame::FUN_0064f6e0(U32, U32, FSFile &file)
{
    S32 error = file.Write(mUnknown5e2);

    if (error == keseOK)
        error = file.Write(mUnknown5e3);
    return error;
}

void EEUIFMainGame::FUN_0064f70d()
{
    UITLScrolling *label = (UITLScrolling *)GetControl(kDialogLabel);

    if (label != NULL && label->GetDisplayMode() == kDisplayShown)
        label->ResumeScrolling();
}

void EEUIFMainGame::FUN_0064f72a(U32 unitID, S32 technology)
{
    UWideString text;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);
    EEUnit *unit = (EEUnit *)player->FUN_0055fafb(unitID);

    if (unit != NULL && node != NULL && unit->mComplexUnit != NULL) {
        if (player->FUN_0055574d(technology, unit->mComplexUnit->mClass->GetIndex(), 1, true, 3, NULL)) {
            gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundPlacing)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
            mBuild->mTechnology = technology;
            FUN_0064fc01(kModeBuild);
            FUN_005f4608(GetMouseLocation(), node->GetMadeObject(), player, 0.0f, false);
        } else {
            gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundCannot)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
            gResource->GetString(kStringCannotBuild, text);
            gUserInterfaceThread->FUN_00661f79(text, 0);
        }
    }
}

void EEUIFMainGame::FUN_0064f86c(S32 technology)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[node->GetMadeObject()];
    U32 unitSet = node->FUN_0042e31f(0);

    if (unitClass != NULL && node != NULL) {
        mBuild->mTechnology = technology;
        mGate.SetTechnology(technology);
        mGate.SetUnitSet(unitSet);
        mGate.SetClass(unitClass);
        (&mGate)->FUN_0063fb76(player->GetPlayerNumber());
        FUN_0064fc01(kModeGate);
        gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundPlacing)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    }
}

void EEUIFMainGame::FUN_0064f92a(S32 technology)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);

    if (EEUnitClass::DAT_009418a0[node->GetMadeObject()] != NULL && node != NULL) {
        mBuild->mTechnology = technology;
        mWall.SetTechnology(technology);
        (&mWall)->FUN_0063fdcd(player->GetPlayerNumber());
        FUN_0064fc01(kModeWall);
        gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundPlacing)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    }
}

void EEUIFMainGame::FUN_0064f9c3(S32 technology)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);
    EESelectedGroup *selection = player->mPredictedSelection;
    EEComplexUnit *unit = selection->FUN_0055d82a() != 0 ? selection->FUN_0055d81b(0) : NULL;

    if (unit != NULL && node != NULL && (U32)node->GetField_cc() > 0) {
        EECalamityClass *calamityClass = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());

        if (calamityClass != NULL) {
            EEACalamity *action = mCalamity;

            action->mTechnology = technology;
            action->mCalamity = calamityClass;
            mCalamity->FUN_004aef89(unit->mUnitID);
            if (calamityClass->Slot14() == 1)
                mCalamity->FUN_00401b59(GetMouseLocation());
            else {
                FUN_0064fc01(kModeCalamity);
                GetControl(kCancelButton)->SetDisplayMode(kDisplayShown);
                if (technology == kVolcanoTechnology) {
                    U32 unitClass = dynamic_cast<EECCVolcano *>(calamityClass)->mUnitClass;

                    FUN_005f4608(GetMouseLocation(), unitClass, player, 0.0f, false);
                }
                if (gUIManager->mUnknown12c != NULL)
                    gUIManager->mUnknown12c->mUnknown5df = true;
            }
        }
    }
}

void EEUIFMainGame::FUN_0064fb04(U32 height)
{
    for (S32 i = kFirstChatLine; i < kLastChatLine + 1; i++) {
        EEUICChatLine *line = (EEUICChatLine *)GetControl(i);

        if (line != NULL)
            line->mUnknownc8 = height;
    }
}

void EEUIFMainGame::FUN_0064fb30()
{
    if (EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d82a() > 0) {
        FUN_0064fc01(kModeHeal);
        gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundPlacing)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
        GetControl(kCancelButton)->SetDisplayMode(kDisplayShown);
        if (gUIManager->mUnknown12c != NULL)
            gUIManager->mUnknown12c->mUnknown5df = true;
    }
}

void EEUIFMainGame::FUN_0064fbb3(U32 keys)
{
    mUnknown5d4 = keys;
    SetHotKeyGroupEnabled(2, true);
    switch (mUnknown5d4) {
    case 0:
        SetHotKeyGroupEnabled(0, true);
        SetHotKeyGroupEnabled(1, false);
        break;
    case 1:
        SetHotKeyGroupEnabled(0, false);
        SetHotKeyGroupEnabled(1, true);
        break;
    case 2:
        SetHotKeyGroupEnabled(0, true);
        SetHotKeyGroupEnabled(1, true);
        break;
    }
}

void EEUIFMainGame::FUN_0064fc01(U32 mode)
{
    EEWorld::DAT_00918300.mUnknownb18->Enter();
    EEWorld::DAT_00918300.FUN_0052e1ad();
    EEWorld::DAT_00918300.mUnknownb18->Leave();
    GetManager()->ForceUIUpdate();
    if (gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00661fd4();
    if (mUnknown5c0 == kModeWall)
        (&mWall)->FUN_0063fe19();
    else if (mUnknown5c0 == kModeGate)
        (&mGate)->FUN_0063fbbc();
    mUnknown5c0 = mode;
}

void EEUIFMainGame::FUN_0064fc73()
{
    for (U32 i = 0; i < 22; i++)
        GetBackgroundByID(i + 103)->SetVisibility(false);
    GetBackgroundByID(100)->SetVisibility(false);
    GetBackgroundByID(101)->SetVisibility(false);
    GetBackgroundByID(144)->SetVisibility(false);
    GetBackgroundByID(143)->SetVisibility(false);
    GetBackgroundByID(145)->SetVisibility(false);
    for (S32 group = 0; group < 3; group++)
        GetEntityGroup(group)->Disable();
}

void EEUIFMainGame::FUN_0064fcfb()
{
    UITLScrolling *label = (UITLScrolling *)GetControl(kDialogLabel);
    UIBitmap *picture = (UIBitmap *)GetControl(kDialogPicture);

    if (label != NULL) {
        label->StopScrolling();
        label->SetDisplayMode(kDisplayHidden);
    } else
        gPhysicsThread->FUN_0054768f();
    if (picture != NULL)
        picture->SetDisplayMode(kDisplayHidden);
    FUN_0064fb04(0);
}

void EEUIFMainGame::FUN_0064fd4e()
{
    std::vector<WonderTime_0065051d> times;
    UWideString text;
    UWideString other;
    UWideString format;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    UITextLabel *label;
    U32 i;
    S32 control;

    FUN_005248d4();
    for (control = kFirstResourceLabel; control < kFirstResourceLabel + 5; control++) {
        S32 amount = player->mResources[control - kFirstResourceLabel + 2];

        label = (UITextLabel *)GetControl(control);
        if (amount != label->GetTextAsInt(0))
            label->SetText(amount);
    }
#ifdef PORT
    ComfortsShowNumbers(this);
#endif
    label = (UITextLabel *)GetControl(kPopulationLabel);
    sprintf(text, "%d/%d", player->FUN_00556e11(false, false), player->FUN_00556ebc(0));
    if (label->GetText(0) != text)
        label->SetText(text);
    if (EEWorld::DAT_00918300.mUnknownb96 == true) {
        for (i = 0; i < EEWorld::DAT_00918300.FUN_0044131b(); i++) {
            EEVCWonder *wonders = EEWorld::DAT_00918300.GetTeam(i).mVictoryCondition;
            U32 time;
            EEPlayer *owner = wonders->FUN_0052c3f9(time);

            if (owner != NULL)
                times.push_back(WonderTime_0065051d(owner, wonders, time));
        }
        std::sort(times.begin(), times.end());
        control = kFirstWonderLabel;
        for (i = 0; i < times.size(); i++) {
            if (control >= kLastWonderLabel + 1)
                break;
            GEText *shown;

            label = (UITextLabel *)GetControl(control);
            label->SetDisplayMode(kDisplayShown);
            shown = label->GetGEText();
            shown->SetFgColor(times[i].mPlayer->mColor);
            gResource->GetString(kStringWonderTime, format);
            sprintf(other, format, (const char *)times[i].mPlayer->FUN_0055d817(), times[i].GetTime());
            label->SetText(other);
            control++;
        }
        for (; i < 5; i++)
            GetControl(kFirstWonderLabel + i)->SetDisplayMode(kDisplayHidden);
    }
    label = (UITextLabel *)GetControl(kClockLabel);
    if (!EEWorld::DAT_00918300.mUnknownba0) {
        switch (mUnknown5d8) {
        case 2:
            label->SetDisplayMode(kDisplayShown);
            gResource->GetString(kStringFramesPerSecond, format);
            i = UMCeil(DAT_00919794->GetFramesPerSecond(GetManager()->GetScreen()));
            sprintf(other, "%s: %d", (const char *)format, i);
            label->SetText(other);
            break;
        case 1:
            label->SetDisplayMode(kDisplayShown);
            label->SetText(gPhysicsThread->FUN_005462e4());
            break;
        default:
            label->SetDisplayMode(kDisplayHidden);
            break;
        }
    } else
        label->SetDisplayMode(kDisplayHidden);
    if (DAT_0091984c != NULL && DAT_0091984c->GetIsGamePaused() && EEWorld::DAT_00918300.mTeams.size() > 0) {
        label = (UITextLabel *)GetControl(kStateLabel);
        gResource->GetString(kStringWaiting, other);
        label->SetText(other);
        label->SetDisplayMode(kDisplayShown);
        gSoundManager->SetIsMuted(true);
    } else if (player->mUnknowna30 != 0) {
        gSoundManager->SetIsMuted(true);
        FUN_0064eb02(player->mUnknowna30 == 1);
    } else {
        GetControl(kStateLabel)->SetDisplayMode(kDisplayHidden);
        if (gSoundManager->GetIsMuted())
            gSoundManager->SetIsMuted(false);
    }
    if (mUnknown5d0 > 2) {
        GetControl(26)->SetDirty(true);
        mUnknown5d0 = 0;
    }

    unsigned short players = EEWorld::DAT_00918300.mField_b94;
    unsigned short mask = 1;

    for (control = kFirstPlayerPicture, i = 1; control >= kLastPlayerPicture; control--, i++) {
        if (players & mask) {
            ((UIBitmap *)GetControl(control))->GetBitmap()->SetColor(EEWorld::DAT_00918300.GetPlayer(i)->mColor);
            GetControl(control)->SetDisplayMode(kDisplayShown);
        } else
            GetControl(control)->SetDisplayMode(kDisplayHidden);
        mask <<= 1;
    }
    if (EEWorld::DAT_00918300.mScenarioManager->mMedia.mInstructions.GetLength() > 0)
        GetControl(109)->SetDisplayMode(kDisplayShown);
    else {
        GetControl(109)->SetDisplayMode(kDisplayHidden);
        GetControl(235)->SetDisplayMode(kDisplayHidden);
    }
    if (FUN_005c2c07() > 0)
        GetControl(253)->SetDisplayMode(kDisplayShown);
    else
        GetControl(253)->SetDisplayMode(kDisplayHidden);
    if (!mUnknown5de)
        FUN_0065029e();
    SPEND(24, EEWorld::DAT_00918300.mUnknown9c0.size());
}

void EEUIFMainGame::FUN_0065029e()
{
    const GERectangle &view = DAT_00919794->GetViewport(DAT_00918ea8.mValues.mScreenID).GetViewRectangle();
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEComplexUnit *first = player->mPredictedSelection->FUN_004039d7();
    S32 pointer = kPointerUsual;
    U32 selected = player->mPredictedSelection->mUnknown38;
    bool withMarked = selected & 1;

    if ((GetMouseOverControl() == NULL || GetMouseOverControl() == GetControl(kCommandUnitsControl)) && first != NULL
        && first->mHitPoints > 0 && selected != 0 && view.Contains(gMouse->mPosition)) {
        EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->mPosition, withMarked);

        if (unit != NULL) {
            bool isHidden = !FUN_00631b64(unit, player, true);
            U32 flags = unit->mClass->mUnknown4dc;
            S32 other;

            if (unit->mLink != NULL && IS_UNTOUCHABLE(unit->mComplexUnit))
                pointer = kPointerCantAttack;
            else if (flags != 0) {
                if ((selected & 0x10) == 0x10 && (other = FUN_0064eb64(unit, flags, isHidden)) != 0)
                    pointer = other;
                if (((selected & 4) == 4 || first->mClass->mIsInSet81)
                    && (other = FUN_0064f232(unit, flags, selected, isHidden)) != 0)
                    pointer = other;
                if ((selected & 0x40) == 0x40 && (other = FUN_0064f1e0(unit, flags, isHidden)) != 0)
                    pointer = other;
                if ((selected & 1) == 1 && (other = FUN_0064ec5f(unit, flags, selected, isHidden)) != 0)
                    pointer = other;
                if ((selected & 2) == 2 && (other = FUN_0064f128(unit, flags, selected, isHidden)) != 0)
                    pointer = other;
            }
            unit->FUN_004fcad3();
        }
    }
    SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
    gMouse->mPointer = pointer;
}

void EEUIFMainGame::FUN_00650480()
{
    for (S32 i = kFirstSavedGroup; i <= kLastSavedGroup; i++) {
        if (GetControl(i) != NULL)
            dynamic_cast<EEUIBSavedGroup *>(GetControl(i))->FUN_0063f9c6();
    }
}

void EEUIFMainGame::FUN_006504c2()
{
    UIControl *control = GetControl(kUnitIconBar);

    if (control != NULL)
        dynamic_cast<EEUICUnitIconBar *>(control)->FUN_00644844();
}

// the same code as others, which the linker folds
void Class_0064c3a1::FUN_005248d4()
{
}

void Class_0064c3a1::FUN_006048ab(const GE2DPoint &)
{
}

void EEUIFMainGame::FUN_005248d4()
{
}
