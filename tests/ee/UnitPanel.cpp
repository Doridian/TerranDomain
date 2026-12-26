// The panel for the selected units: the timers of a temple, and what the
// button that improves a unit says. The controls and the texts are stood in for.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/lle/UIButton.h"
#include "../../src/lle/UResourceFile.h"
#include "../../src/lle/UWideString.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUCUpgradeTable.h"
#include "../../src/ee/EEUIBUpgrade.h"
#include "../../src/ee/EEUIFMGMainGroup.h"
#include "../../src/ee/EEUIFMainGame.h"
#include "../../src/ee/EEUIFScenarioEditor.h"
#undef private
#undef protected

static const S32 kPanelControls = 256;

static Made<EEUIFMainGame> sPanelForm;
static Made<EEUIFMGMainGroup> sPanel;
static Made<EETechTree> sTree;
static Made<UIButton> sPanelControls[kPanelControls];
static UIControl *sPanelPointers[kPanelControls];
static Virtuals sPanelVirtuals, sSelectionVirtuals;

static void ByLibrary(const char *mangled, void *by)
{
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), mangled), by);
}

static void PutText(const UWideString &text)
{
    const char *all = (const char *)text;

    sTest->Put(text.GetLength());
    if (text.GetLength() != 0)
        sTest->Put(all, text.GetLength());
}

static void PutPlace(void *control) { sTest->Put((S32)((Made<UIButton> *)control - sPanelControls)); }

static void __fastcall SetMode(void *control, int, U32 mode)
{
    sTest->Put("mode");
    PutPlace(control);
    sTest->Put(mode);
}

static void __fastcall SetButtonText(UIButton *button, int, const UWideString &text, GEFont *)
{
    sTest->Put("text");
    PutPlace(button);
    PutText(text);
}

DIFFTEST(PanelTimers, "EEUIFMGMainGroup::FUN_006522c6")
{
    static U32 sQueues[4][sizeof(EEGoalQueueContainer) / 4];
    void (EEUIFMGMainGroup::*show)(EEUnit *);
    S32 i;

    t.Function(show);
    sTest = &t;
    sPanelVirtuals.Fill(Watch("another of a control", ":v"));
    sPanelVirtuals.Set(0x68 / 4, SetMode);
    for (i = 0; i < kPanelControls; i++) {
        sPanelVirtuals.Give((U32 *)(UIButton *)sPanelControls[i]);
        sPanelPointers[i] = sPanelControls[i];
    }
    sPanelForm->mControls = sPanelPointers;
    sPanel->mForm = sPanelForm;
    ByLibrary("?SetText@UIButton@@QAEXABVUWideString@@PAVGEFont@@@Z", SetButtonText);
    while (t.Case(5000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];

        unit->mPlayer = sPlayers[t.Random(0, 2)];
        ((EEPlayer *)unit->mPlayer)->mTechTree = sTree;
        sTree->mCurrentEpoch = t.Random(8, 11);
        unit->mClass->mIndex = t.OneIn(5) ? 65 : 66;
        ((U32 *)&unit->mGoalQueues)[1] = (U32)sQueues[0];               // the vector's begin and ends
        ((U32 *)&unit->mGoalQueues)[2] = ((U32 *)&unit->mGoalQueues)[3] = (U32)sQueues[4];
        for (i = 0; i < 4; i++) {
            EEGoalQueueContainer &queue = unit->GetGoalQueue(i);

            queue.mUnknown24 = !t.OneIn(3);
            queue.mUnknown1c = sPhysics->mTime - t.Random(0, 1000);
            queue.mUnknown20 = t.Random(1000, 200000);
        }
        for (i = 0; i < 9; i++) {
            static const S32 kOrders[] = { 0, 1, 2, 11, 12, 13, 12, 49, 50, -1 };

            unit->mClass->mField_16c[i] = kOrders[t.Random(0, 9)];
        }
        (sPanel->*show)(unit);
    }
}

static S32 __fastcall ResourceText(UResourceFile *, int, S32 id, UWideString &text)
{
    sTest->Put(id);
    text = "a string";
    return 0;
}

static bool __fastcall OwnHelp(const UIControl *, int, UWideString &text)
{
    sTest->Put("the control's");
    text = "help";
    return true;
}

static void PutUpgrade(const EEUnitClassUpgrade *upgrade)
{
    sTest->Put((S32)((Made<EEUnitClassUpgrade> *)upgrade - sUpgrades));
}

static void __fastcall ImprovementName(EEUnitClassUpgrade *upgrade, int, UWideString &text, U32 kind)
{
    sTest->Put("name");
    PutUpgrade(upgrade);
    sTest->Put(kind);
    text = "a name";
}

static void __fastcall ImprovementLevel(EEUnitClassUpgrade *upgrade, int, UWideString &text, U32 kind, S32 level)
{
    sTest->Put("level");
    PutUpgrade(upgrade);
    sTest->Put(kind);
    sTest->Put(level);
    text = "a level";
}

static bool __fastcall CanImprove(char *improvement, int, U32 unitClass, S32 kind)
{
    sTest->Put("can improve");
    PutUpgrade((EEUnitClassUpgrade *)(improvement - offsetof(EEUnitClassUpgrade, mImprovement)));
    sTest->Put(unitClass);
    sTest->Put(kind);
    return sTest->OneIn(2);
}

static void PutImproved(EEPlayer *player, U32 unitClass, S32 kind)
{
    sTest->Put((S32)((Made<EEPlayer> *)player - sPlayers));
    sTest->Put(unitClass);
    sTest->Put(kind);
}

static bool __fastcall CannotImprove(EEPlayer *player, int, U32 unitClass, S32 kind)
{
    sTest->Put("cannot improve");
    PutImproved(player, unitClass, kind);
    return sTest->OneIn(3);
}

static S32 __fastcall LevelOf(EEPlayer *player, int, U32 unitClass, S32 kind)
{
    sTest->Put("its level");
    PutImproved(player, unitClass, kind);
    return sTest->Random(-1, 9);
}

static Made<EETechTreeNode> sNode;

static EETechTreeNode *__fastcall NodeOf(EETechTree *, int, S32 id)
{
    sTest->Put("node");
    sTest->Put(id);
    return sTest->OneIn(4) ? NULL : (EETechTreeNode *)sNode;
}

static void __fastcall CostOf(EETechTreeNode *, int, UWideString &text, S32 object, float factor)
{
    sTest->Put("cost");
    sTest->Put(object);
    sTest->Put(factor);
    text = "a cost";
}

DIFFTEST(UpgradeHelp, "EEUIBUpgrade::GetHelpString")
{
    static Made<EEUIBUpgrade> sButton;
    static Made<EEUIFScenarioEditor> sEditor;
    static Made<EESelectedGroup> sSelection;
    static Made<EEUCUpgradeTable> sTables[kThings];
    static EEUnit *sEdited[1];
    EEUnitClass **classes;
    bool (EEUIBUpgrade::*help)(UWideString &) const;
    S32 i;

    t.Function(help);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sTest = &t;
    sSelectionVirtuals.Fill(Watch("another of the selection", ":v"));
    sSelectionVirtuals.Set(0x14 / 4, Watch("a selected unit", "i:w"));
    sSelectionVirtuals.Set(0x18 / 4, Watch("how many are selected", ":r"));
    sSelectionVirtuals.Give((U32 *)(EESelectedGroup *)sSelection);
    gResource = (UResourceFile *)&sNode;        // no more than an address
    sButton->mForm = sEditor;
    ByLibrary("?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z", ResourceText);
    ByLibrary("?GetHelpString@UIControl@@UBE_NAAVUWideString@@@Z", OwnHelp);
    Replace(t, "EEUnitClassUpgrade::FUN_00627915", ImprovementName);
    Replace(t, "EEUnitClassUpgrade::FUN_006278fd", ImprovementLevel);
    Replace(t, "EETechTree::FUN_004019a1", NodeOf);
    Replace(t, "EETechTreeNode::FUN_005be9f9", CostOf);
    Replace(t, "EEPlayer::FUN_00556c16", CannotImprove);
    Replace(t, "EEPlayer::FUN_00556b41", LevelOf);
    Replace(t, "EEUnitClassImprovement::FUN_006266b5", CanImprove);
    while (t.Case(5000)) {
        U32 *units = (U32 *)&sEditor->mSelection;   // its begin and ends
        UWideString text(t.OneIn(2) ? "" : "before");

        MakeWorld(t);
        for (i = 0; i < kThings; i++) {
            sClasses[i]->mIndex = 20 + i;
            sClasses[i]->mTech = t.Random(0, 50);
            sClasses[i]->mUpgrade = sTables[i];
            classes[20 + i] = t.OneIn(5) ? NULL : (EEUnitClass *)sClasses[i];
            for (S32 j = 0; j < kUpgradeCount; j++) {
                sTables[i]->mUpgrades[j].mStep = t.OneIn(3) ? 0.0f : t.RandomFloat(-1.0f, 3.0f);
                sTables[i]->mUpgrades[j].mCost = t.RandomFloat(0.0f, 3.0f);
            }
        }
        for (i = 0; i < 3; i++) {
            sPlayers[i]->mPredictedSelection = sSelection;
            sPlayers[i]->mTechTree = sTree;
        }
        EEWorld::DAT_00918300.mUnknownb9b = !t.OneIn(5);
        sButton->mIsEditor = t.OneIn(3);
        sButton->mImprovement = !sButton->mIsEditor && t.OneIn(6) ? kUpgradeNone : t.Random(0, kUpgradeCount - 1);
        sEdited[0] = sThings[t.Random(0, kThings - 1)];
        units[1] = (U32)sEdited;
        units[2] = units[3] = (U32)(sEdited + 1);
        t.Put((sButton->*help)(text));
        PutText(text);
    }
}
