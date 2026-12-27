// The events of the form with the statistics after a game (EEUIEPGSE*): its tabs, the players' lines in the graphs, and
// leaving it. What fills it when it opens isn't decompiled yet.
#include "EEUIPGSLineGraph.h"

#include "../lle/ErrorSystem.h"
#include "../lle/UIBitmap.h"
#include "../lle/UIForm.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIStatusBar.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EECampaignFormManager.h"
#include "EEPGSFormManager.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWonNet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <mbstring.h>

// The form's controls, and the texts (our names)
const U32 kGraph = 0;
const U32 kPlayerName = 1;                      // to 16, and the next two the same
const U32 kPlayerCheckBox = 17;
const U32 kPlayerTeam = 1516;
const U32 kSummaryTab = 34;
const U32 kTimelineTab = 35;
const U32 kMilitaryTab = 36;
const U32 kEconomyTab = 37;
const U32 kEpochTab = 38;
const U32 kSocietyTab = 39;
const U32 kMiscellaneousTab = 40;
const U32 kTitle = 43;
const U32 kValue = 50;                           // to 757: a table's, as numbers and bars,
const U32 kGoldStar = 758;                      // and what the best has
const U32 kEpochTitle = 520;                    // to 533
const U32 kFormCampaignScenarios = 33;
const U32 kEventPlayerChecked = 152;            // the events' numbers in the database, for the first player
const U32 kEventPlayerUnChecked = 168;
const S32 kStringStatistics = 0x7a00;
const S32 kStringSeparator = 0x7a31;
const S32 kStringSummary = 0x7a05;
const S32 kStringTimeline = 0x7a06;
const S32 kStringMilitary = 0x7a07;
const S32 kStringEconomy = 0x7a08;
const S32 kStringEpoch = 0x7a09;
const S32 kStringSociety = 0x7a0a;
const S32 kStringMiscellaneous = 0x7a0c;

static U32 DAT_00919440;                        // the tab
static std::vector<U32> DAT_00941368;           // the groups of the controls that were made for this game,
static std::vector<U32> DAT_00941378;           // and their indices
static U32 DAT_00941388;                        // which graph comes next

static void FUN_005d2a97(UIForm *form);
static void FUN_005d2bf2(UIForm *form, float opacity);
static void FUN_005d336c(UIForm *form, U32 player, bool isEnabled);
static void FUN_005d3c95(UIForm *form);

S32 EEUIEPGSETabSummary::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString title;
    UWideString separator;
    UWideString name;

    DAT_00919440 = 1;

    UITextLabel *label = (UITextLabel *)form->GetControl(kTitle);

    gResource->GetString(kStringStatistics, title);
    gResource->GetString(kStringSeparator, separator);
    gResource->GetString(kStringSummary, name);
    sprintf(text, "%s %s %s", (const char *)title, (const char *)separator, (const char *)name);
    label->SetText(text);
    FUN_005d2a97(form);
    form->GetEntityGroup(1)->Enable();
    return keseOK;
}

// Gives one rectangle the top and the bottom of another (our name)
inline void SetHeightOf(GERectangle &rectangle, const GERectangle &other)
{
    float top = other.GetTop();
    float bottom = other.GetBottom();

    rectangle.SetBottom(bottom);
    rectangle.SetTop(top);
}

// Hides what the tabs show. Without the economy's tab, the others of its row go to the middle, over those of the second
static void FUN_005d2a97(UIForm *form)
{
    GERectangle rectangle;

    for (U32 i = 1; i <= 7; i++)
        form->GetEntityGroup(i)->Disable();
    if (EEWorld::DAT_00918300.mUnknownd8.mUnknown36 == true) {
        form->GetControl(kEconomyTab)->SetDisplayMode(kDisplayHidden);
        rectangle = form->GetControl(kTimelineTab)->GetRectangle();
        SetHeightOf(rectangle, form->GetControl(kSummaryTab)->GetRectangle());
        form->GetControl(kSummaryTab)->SetRectangle(rectangle);
        rectangle = form->GetControl(kEpochTab)->GetRectangle();
        SetHeightOf(rectangle, form->GetControl(kMilitaryTab)->GetRectangle());
        form->GetControl(kMilitaryTab)->SetRectangle(rectangle);
        rectangle = form->GetControl(kMiscellaneousTab)->GetRectangle();
        SetHeightOf(rectangle, form->GetControl(kSocietyTab)->GetRectangle());
        form->GetControl(kSocietyTab)->SetRectangle(rectangle);
    }
    FUN_005d2bf2(form, 0.0f);
}

static void FUN_005d2bf2(UIForm *form, float opacity)
{
    for (U32 i = 0; i < 16; i++) {
        UIControl *control = form->GetControl(kPlayerName + i);

        control->SetBgOpacity(opacity);
        control->SetDirty(true);
    }
}

S32 EEUIEPGSETabTimeLine::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString title;
    UWideString separator;
    UWideString name;

    DAT_00919440 = 2;

    UITextLabel *label = (UITextLabel *)form->GetControl(kTitle);

    gResource->GetString(kStringStatistics, title);
    gResource->GetString(kStringSeparator, separator);
    gResource->GetString(kStringTimeline, name);
    sprintf(text, "%s %s %s", (const char *)title, (const char *)separator, (const char *)name);
    label->SetText(text);
    FUN_005d2a97(form);
    form->GetEntityGroup(2)->Enable();
    FUN_005d2bf2(form, 0.38f);
    return keseOK;
}

S32 EEUIEPGSETabMilitary::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString title;
    UWideString separator;
    UWideString name;

    DAT_00919440 = 3;

    UITextLabel *label = (UITextLabel *)form->GetControl(kTitle);

    gResource->GetString(kStringStatistics, title);
    gResource->GetString(kStringSeparator, separator);
    gResource->GetString(kStringMilitary, name);
    sprintf(text, "%s %s %s", (const char *)title, (const char *)separator, (const char *)name);
    label->SetText(text);
    FUN_005d2a97(form);
    form->GetEntityGroup(3)->Enable();
    return keseOK;
}

S32 EEUIEPGSETabEconomy::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString title;
    UWideString separator;
    UWideString name;

    DAT_00919440 = 4;

    UITextLabel *label = (UITextLabel *)form->GetControl(kTitle);

    gResource->GetString(kStringStatistics, title);
    gResource->GetString(kStringSeparator, separator);
    gResource->GetString(kStringEconomy, name);
    sprintf(text, "%s %s %s", (const char *)title, (const char *)separator, (const char *)name);
    label->SetText(text);
    FUN_005d2a97(form);
    form->GetEntityGroup(4)->Enable();
    return keseOK;
}

S32 EEUIEPGSETabEpoch::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString title;
    UWideString separator;
    UWideString name;

    DAT_00919440 = 5;

    UITextLabel *label = (UITextLabel *)form->GetControl(kTitle);

    gResource->GetString(kStringStatistics, title);
    gResource->GetString(kStringSeparator, separator);
    gResource->GetString(kStringEpoch, name);
    sprintf(text, "%s %s %s", (const char *)title, (const char *)separator, (const char *)name);
    label->SetText(text);
    FUN_005d2a97(form);
    form->GetEntityGroup(5)->Enable();
    return keseOK;
}

S32 EEUIEPGSETabSociety::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString title;
    UWideString separator;
    UWideString name;

    DAT_00919440 = 6;

    UITextLabel *label = (UITextLabel *)form->GetControl(kTitle);

    gResource->GetString(kStringStatistics, title);
    gResource->GetString(kStringSeparator, separator);
    gResource->GetString(kStringSociety, name);
    sprintf(text, "%s %s %s", (const char *)title, (const char *)separator, (const char *)name);
    label->SetText(text);
    FUN_005d2a97(form);
    form->GetEntityGroup(6)->Enable();
    return keseOK;
}

S32 EEUIEPGSETabMisc::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString title;
    UWideString separator;
    UWideString name;

    DAT_00919440 = 7;

    UITextLabel *label = (UITextLabel *)form->GetControl(kTitle);

    gResource->GetString(kStringStatistics, title);
    gResource->GetString(kStringSeparator, separator);
    gResource->GetString(kStringMiscellaneous, name);
    sprintf(text, "%s %s %s", (const char *)title, (const char *)separator, (const char *)name);
    label->SetText(text);
    FUN_005d2a97(form);
    form->GetEntityGroup(7)->Enable();
    return keseOK;
}

// (our name)
inline void SetText(UWideString &wide, const char *text)
{
    UWideString other(text);

    wide = other;
}

S32 EEUIEPGSEExit::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString file;
    UWideString unknown;
    UWideString name;

    name = EEWorld::DAT_00918300.mUnknownd8.mUnknown10;
    if (EEWorld::DAT_00918300.mUnknownd8.mUnknown37) {
        UIForm *campaigns = gUIManager->GetFormByID(kFormCampaignScenarios);
        EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
        Class_00672a14 *campaign = &manager->mCampaign;

        {
            UWideString directory("Campaigns\\");

            file = directory + name + DAT_009196f8;
        }
        if (campaign->FUN_00672f9f(file, unknown, false)) {
            manager->mUnknownc8 = name;
            manager->mUnknownf0 = campaign->FUN_00672f98();
            manager->mTitle = campaign->FUN_00672f86();
            if (_mbsicmp((const unsigned char *)(const char *)name, (const unsigned char *)(const char *)DAT_00913ae8) != 0
                && _mbsicmp((const unsigned char *)(const char *)name, (const unsigned char *)(const char *)DAT_00913ad0) != 0)
                manager->mUnknown10c = false;
            else
                manager->mUnknown10c = true;
            campaigns->SetFormOpenEvent(new EEUIECSSEFormOpen);         // docs/BUGS.md
            campaigns->SetFormCloseEvent(new EEUIECSSEFormClose);
            gUserInterfaceThread->FUN_00661e5d(campaigns);
        } else {
            SetText(manager->mUnknownc8, "");
            SetText(manager->mUnknownf0, "");
            SetText(manager->mTitle, "");
            gUserInterfaceThread->FUN_00661db4(NULL);
        }
    } else
        gUserInterfaceThread->FUN_00661db4(NULL);
    return keseOK;
}

S32 EEUIEPGSEPlayerChecked::ProcessEvent(UIForm *form, UIEntity *)
{
    FUN_005d336c(form, mEvent - kEventPlayerChecked, true);
    return keseOK;
}

// Shows or hides a player's line in all graphs
static void FUN_005d336c(UIForm *form, U32 player, bool isEnabled)
{
    UGraph graph;
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);

    graph = lines->GetShown();
    graph.SetIsSeriesEnabled(player, isEnabled);
    lines->SetShown(graph);
    for (U32 i = 1; i < kNumStatisticsGraphs; i++) {
        graph = lines->FUN_0065f036(i);
        graph.SetIsSeriesEnabled(player, isEnabled);
        lines->FUN_0065f01b(graph, i);
    }
    lines->SetDirty(true);
}

S32 EEUIEPGSEPlayerUnChecked::ProcessEvent(UIForm *form, UIEntity *)
{
    FUN_005d336c(form, mEvent - kEventPlayerUnChecked, false);
    return keseOK;
}

EEPGSFormManager::EEPGSFormManager()
{
    mUnknown34c = 0;
    mUnknown348 = -1;
}

EEPGSFormManager::~EEPGSFormManager()
{
}

// Hides the players and all values
static void FUN_005d3c95(UIForm *form)
{
    U32 i;

    for (i = 0; i < 16; i++) {
        UIControl *name = form->GetControl(kPlayerName + i);
        UIControl *checkBox = form->GetControl(kPlayerCheckBox + i);
        UIControl *team = form->GetControl(kPlayerTeam + i);

        name->SetDisplayMode(kDisplayHidden);
        checkBox->SetDisplayMode(kDisplayHidden);
        team->SetDisplayMode(kDisplayHidden);
    }
    for (i = kValue; i <= 757; i++) {
        UIBitmap *star = dynamic_cast<UIBitmap *>(form->GetControl(i + kGoldStar - kValue));
        UIStatusBar *bar = dynamic_cast<UIStatusBar *>(form->GetControl(i));

        if (bar != NULL)
            bar->SetDisplayMode(kDisplayHidden);
        if (star != NULL)
            star->SetDisplayMode(kDisplayHidden);
    }
    for (i = kEpochTitle; i <= 533; i++) {
        if (form->GetControl(i) != NULL)
            form->GetControl(i)->SetDisplayMode(kDisplayHidden);
    }
}

S32 EEUIEPGSEClose::ProcessEvent(UIForm *form, UIEntity *)
{
    UGraph graph;
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);
    U32 i;

    for (i = 1; i < kNumStatisticsGraphs; i++) {
        graph = lines->FUN_0065f036(i);
        graph.ClearAllSeries();
        lines->FUN_0065f01b(graph, i);
    }
    for (i = 0; i < DAT_00941378.size(); i++) {
        UIControl *control = form->GetControl(DAT_00941378[i]);

        form->RemoveControl(control, DAT_00941368[i]);
        delete control;
    }
    DAT_00941378.clear();
    DAT_00941368.clear();
    DAT_00918ea8.FUN_0052aa81();
    if (DAT_00919850 != NULL)
        DAT_00919850->FUN_004c86a0(0);
    return keseOK;
}

S32 EEUIEPGSENextGraph::ProcessEvent(UIForm *form, UIEntity *)
{
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);

    if (DAT_00941388 == 0)
        lines->FUN_0065eff0(13);
    else if (DAT_00941388 == 1)
        lines->FUN_0065eff0(14);
    else if (DAT_00941388 == 2)
        lines->FUN_0065eff0(23);
    DAT_00941388 = (DAT_00941388 + 1) % 3;
    return keseOK;
}
