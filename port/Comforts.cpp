#include "Comforts.h"

#include "../src/common/Look.h"
#include "../src/ee/EEComplexUnit.h"
#include "../src/ee/EEMessages.h"
#include "../src/ee/EEPlayer.h"
#include "../src/ee/EESelectedGroup.h"
#include "../src/ee/EETechTree.h"
#include "../src/ee/EEUGGather.h"
#include "../src/ee/EEUnitAction.h"
#include "../src/ee/EEUnitClass.h"
#include "../src/ee/EEUnitClassUpgrade.h"
#include "../src/ee/EEUserInterface.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/EmpireEarth.h"
#include "../src/ee/UnitAIWords.h"
#include "../src/ee/UnitClassRows.h"
#include "../src/lle/UIControlsTable.h"
#include "../src/lle/NESynchronousCommunications.h"
#include "../src/lle/UIForm.h"
#include "../src/lle/UITextLabel.h"
#include "../src/lle/URegistry.h"

#include <vector>

static const S32 kCurrentUser = 0x80000001;              // HKEY_CURRENT_USER
static const char *const kSettings = "Software\\SSSI\\Empire Earth\\Game Options";

// --- bars

static U32 GetBars()
{
    static bool isRead = false;
    if (!isRead) {
        S32 value;
        URegistry registry;
        isRead = true;
        gLook.mBars = registry.GetRegistryValue(kCurrentUser, UWideString(kSettings), UWideString("Health Bars"), value) == keseOK
                && value >= 0 && value < kBarsCount ? value : kBarsOfHurt;
    }
    return gLook.mBars;
}

bool ComfortsShowBar(EEUnit &unit)
{
    if (!gLook.mHasComforts || unit.mHitPoints <= 0 || unit.mPlayer == NULL || unit.mPlayer->mPlayerNumber == 0)
        return false;
    U32 bars = GetBars();
    return bars == kBarsOfAll || (bars == kBarsOfHurt && unit.mHitPoints < unit.mUpgrade->mHitPoints);
}

S32 ComfortNextBars::ProcessEvent(UIForm *, UIEntity *)
{
    static const char *const kNames[kBarsCount] = { "Health bars: selected units", "Health bars: damaged units", "Health bars: all units" };
    gLook.mBars = (GetBars() + 1) % kBarsCount;
    S32 value = gLook.mBars;
    URegistry registry;
    registry.CreateRegistryValue(kCurrentUser, UWideString(kSettings), UWideString("Health Bars"), value);
    gUserInterfaceThread->FUN_00661f79(UWideString(kNames[gLook.mBars]), 0);
    return 0;
}

// --- who does what

static bool IsIdle(EEComplexUnit &unit, bool isCitizen)
{
    S32 state = unit.mAction != NULL ? unit.mAction->mState : 0;
    if (unit.mClass->GetIsCitizen() != isCitizen || unit.mHitPoints <= 0 || unit.mTile == NULL)
        return false;
    return state == kStateIdle ? unit.mUpgrade->mSpeed > 0.0f : isCitizen && state == kStateWaitForOpenPosition;
}

static const U32 kFirstLabel = 6;                       // of five, for the resources from kFood on
static const U32 kPopulation = 24;
static const U32 kNumbers = 6;                          // those and the idle
static U32 sNumbers[kNumbers];

void ComfortsAddNumbers(UIForm *form)
{
    // where they end, left of the pictures, if the window is 1024 by 768
    static const float kRights[kNumbers] = { 196, 303, 408, 522, 628, 745 };
    if (!gLook.mHasComforts)
        return;
    for (U32 i = 0; i < kNumbers; i++)
        sNumbers[i] = UIControlsTable::AddCopyAt(form, i < 5 ? kFirstLabel + i : kPopulation, (kRights[i] - 26) / 1024.0f, 700.0f / 768.0f,
                                                 26 / 1024.0f, 21 / 768.0f);
}

void ComfortsShowNumbers(UIForm *form)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    U32 counts[kNumbers] = {};
    if (!gLook.mHasComforts || player == NULL)
        return;
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        EEComplexUnit *citizen = unit->mComplexUnit;
        if (citizen == NULL || unit->mHitPoints <= 0 || !unit->mClass->GetIsCitizen())
            continue;
        EEUGGather *gather = dynamic_cast<EEUGGather *>(citizen->mCurrentGoal);
        if (IsIdle(*citizen, true))
            counts[kNumbers - 1]++;
        else if (gather != NULL && gather->GetResourceTarget() != NULL) {
            U32 resource = gather->GetResourceTarget()->GetResource();
            if (resource >= kFood && resource < kCostCount)
                counts[resource - kFood]++;
        }
    }
    for (U32 i = 0; i < kNumbers; i++) {
        UITextLabel *label = (UITextLabel *)form->GetControl(sNumbers[i]);
        UWideString text;
        if (counts[i] != 0)
            sprintf(text, "%d", counts[i]);
        if (label->GetGEText()->GetFont() != gFontTahoma12) {
            label->ChangeFont(gFontTahoma12);
            label->SetAlignment(2);
            if (i == kNumbers - 1)
                label->GetGEText()->SetFgColor(GEColor(1.0f, 0.85f, 0.2f));
        }
        if (label->GetText(0) != text)
            label->SetText(text);
    }
}

// --- orders

void ComfortsSetRallyOfOthers(EEUnit &first, const GE2DPoint &point, U32 targetID, bool isQueued)
{
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    if (!gLook.mHasComforts)
        return;
    for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
        EEComplexUnit *unit = selection->FUN_0055d81b(i);
        if (unit != &first && unit->mHitPoints > 0 && unit->mClass->mField_234)
            DAT_0091984c->ProcessLocalUserInput(new EEMSetRallyGoal(unit->GetUnitID(), point, targetID, isQueued), kNESlotAll);
    }
}

template <class T> static void SelectThose(T isWanted)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    std::vector<U32> units;
    player->FUN_0055bb9f(NULL, true);
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mComplexUnit != NULL && unit->mHitPoints > 0 && unit->mTile != NULL && isWanted(*unit->mComplexUnit))
            units.push_back(unit->mUnitID);
    if (!units.empty())
        DAT_0091984c->ProcessLocalUserInput(new EEMSelectTheseUnits(units), kNESlotAll);
}

void ComfortsSelectClass(U32 unitClass)
{
    // women and men are two classes, which the original's double click takes as one, too (ee:0050f589)
    if (unitClass == kFemaleCitizen)
        unitClass = kCitizen;
    SelectThose([=](EEComplexUnit &unit) {
        U32 own = unit.mClass->GetIndex();
        return (own == kFemaleCitizen ? (U32)kCitizen : own) == unitClass;
    });
}

S32 ComfortSelectIdle::ProcessEvent(UIForm *, UIEntity *)
{
    SelectThose([this](EEComplexUnit &unit) { return IsIdle(unit, mIsCitizen); });
    return 0;
}
