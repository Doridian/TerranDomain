// The events of the form with the statistics after a game (EEUIEPGSE*): what fills it when it opens, its tabs, the
// players' lines in the graphs, and leaving it.
#include "EETechTree.h"
#include "EEUIPGSLineGraph.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FileSystem.h"
#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEWindow.h"
#include "../lle/TMTimer.h"
#include "../lle/UIBitmap.h"
#include "../lle/UIForm.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIManager.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UIStatusBar.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EECampaignFormManager.h"
#include "EEPGSFormManager.h"
#include "EEStartingResources.h"
#include "EEUIBMapBackground.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUISCIFormManager.h"
#include "EEUserInterface.h"
#include "EEWonNet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "GameReport.h"
#ifdef PORT
#include "../common/Look.h"
#endif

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
#ifdef PORT
#define kGoldStar (IsConquest() ? 790U : 758U)     // and what the best has: The Art of Conquest has an epoch more
#else
const U32 kGoldStar = 758;                      // and what the best has
#endif
const U32 kMilitaryValue = 50;                  // 16 bars for each
const U32 kUnitsLost = 66;
const U32 kBuildingsLost = 98;
const U32 kEconomyValue = 153;
const U32 kSocietyValue = 271;
const U32 kMiscellaneousValue = 371;
const U32 kSummaryValue = 440;
const U32 kEpochTitle = 520;
#ifdef PORT
#define kLastEpochTitle (IsConquest() ? 534U : 533U)
#define kEpochValue (kLastEpochTitle + 1 + (IsConquest() ? 15 : 0))
#define kLastValue (kGoldStar - 1)
#else
const U32 kLastEpochTitle = 533;
const U32 kEpochValue = 534;
const U32 kLastValue = 757;
#endif
const U32 kFormCampaignScenarios = 33;
const U32 kEventPlayerChecked = 152;            // the events' numbers in the database, for the first player
const U32 kEventPlayerUnChecked = 168;
const S32 kStringGraph = 0x79e0;                // the first of the graphs' titles
const S32 kStringGraphTitle = 0x7a01;           // what follows it
const S32 kStringGraphX = 0x7a02;
#ifdef PORT
#define kStringNoEpoch (0x7a30 + (IsConquest() ? 1 : 0))              // an epoch that a player didn't reach
#else
const S32 kStringNoEpoch = 0x7a30;              // an epoch that a player didn't reach
#endif
const S32 kStringStatistics = 0x7a00;
#ifdef PORT
#define kStringSeparator (0x7a31 + (IsConquest() ? 1 : 0))
#else
const S32 kStringSeparator = 0x7a31;
#endif
const S32 kStringSummary = 0x7a05;
const S32 kStringTimeline = 0x7a06;
const S32 kStringMilitary = 0x7a07;
const S32 kStringEconomy = 0x7a08;
const S32 kStringEpoch = 0x7a09;
const S32 kStringSociety = 0x7a0a;
const S32 kStringMiscellaneous = 0x7a0c;

const U32 kBackgroundPicture = (U32)-2;
const U32 kBackgroundVictory = 135;
const U32 kBackgroundDefeat = 142;

// What WON's server was told of a game (our name)
struct GameReport {
    // This is where the original read a server's address from a file, and sent it the report and each player's part. That
    // was WON's, which is gone: a server of ours would be told here
    void Send() {}

    std::vector<GameReportPlayer> mPlayers;
    U32 mGame;                                  // 10 Class_00532be4's mUnknown24
    U32 mTime;                                  // 14
    U32 mPlayerCount;                           // 18
    U32 mPersonCount;                           // 1c
};

ASSERT_SIZE(GameReport, 0x20);

static GameReport DAT_00941330;
static U32 DAT_00919440;                        // the tab
static std::vector<U32> DAT_00941368;           // the groups of the controls that were made for this game,
static std::vector<U32> DAT_00941378;           // and their indices
static U32 DAT_00941388;                        // which graph comes next

static void FUN_005d23e7(UIForm *form, UIStatusBar *first, const UGraph &graph, const GEColor &color, U32 player, U32 group,
                         const UWideString &text);
static void FUN_005d2a97(UIForm *form);
static void FUN_005d2bf2(UIForm *form, float opacity);
static void FUN_005d336c(UIForm *form, U32 player, bool isEnabled);
static void FUN_005d3c95(UIForm *form);
static void FUN_005d3d70(UIForm *form);
static void FUN_005d459c(UIForm *form, const GEColor &color, U32 player);
static void FUN_005d46d2(UIForm *form, const GEColor &color, U32 player);
static void FUN_005d47bb(UIForm *form, const GEColor &color, U32 player);
static void FUN_005d4b02(UIForm *form, const GEColor &color, U32 player);
static void FUN_005d4c76(UIForm *form, const GEColor &color, U32 player);
static void FUN_005d4d29(UIForm *form, const UWideString &name, const GEColor &color, U32 player);

// Of the table with citizens, heroes and wonders
static void FUN_005d22ac(UIForm *form, const GEColor &color, U32 player)
{
    UGraph graph;
    UWideString text;
    Class_00532ba5 result = EEWorld::DAT_00918300.mUnknownd8.GetPlayer(player);
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);

    for (U32 i = 0; i < 6; i++) {
        UIStatusBar *bar = (UIStatusBar *)form->GetControl(kSocietyValue + i * 16);

        text.Clear();
        if (bar != NULL) {
            switch (i) {
            case 0:
                graph = lines->FUN_0065f036(kStatisticWonders);
                break;
            case 1:
                graph = lines->FUN_0065f036(kStatisticHeroes);
                sprintf(text, "%d", result.mStatistics.FUN_0055dd02(kStatisticHeroes));
                break;
            case 2:
                graph = lines->FUN_0065f036(kStatisticCitizens);
                break;
            case 3:
                graph = lines->FUN_0065f036(kStatisticTributePaid);
                break;
            case 4:
                graph = lines->FUN_0065f036(kStatisticTributeReceived);
                break;
            case 5:
                graph = lines->FUN_0065f036(kStatisticTechnologies);
                break;
            }
            FUN_005d23e7(form, bar, graph, color, player, 6, text);
        }
    }
}

// Shows a player's value: as a bar under the first player's, which is made when it isn't there yet, and with a gold star
// for the one who has most. In the epochs' table all bars are full, and there are no stars. The text is the value without
// one
static void FUN_005d23e7(UIForm *form, UIStatusBar *first, const UGraph &graph, const GEColor &color, U32 player, U32 group,
                         const UWideString &text)
{
    GETextureDescription description;

    description.mPixelDepth = form->GetManager()->GetUITextureBitDepth();
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;

    GERectangle rectangle;
    GERectangle starRectangle;
    GERectangle ownRectangle;
    UWideString shown;
    U32 windowHeight = form->GetManager()->GetRasterizer()->GetWindow(form->GetManager()->GetScreen())->GetHeight();
    U32 designedHeight = form->GetDesignedHeight();
    UIStatusBar *bar = dynamic_cast<UIStatusBar *>(form->GetControl(player + first->GetIndex() - 1));

    rectangle.Copy(first->GetRectangle());

    float size = rectangle.GetHeight();
    const float &height = size;                     // rounded, as the original's

    rectangle.SetTop(rectangle.GetTop() + (10.0f / designedHeight * windowHeight + height) * (player - 1));
    rectangle.SetBottom(rectangle.GetTop() + height);
    if (bar == NULL) {
        bar = new UIStatusBar(first->GetId() + player - 1, rectangle, form, player + first->GetIndex() - 1,
                              first->GetBorderThickness());
        bar->SetText(UWideString(), gFontTahoma8);
        form->AddControl(bar, group);
        DAT_00941378.push_back(bar->GetIndex());
        DAT_00941368.push_back(group);
    } else
        bar->SetRectangle(rectangle);

    bool isEpoch = bar->GetIndex() >= kEpochValue && bar->GetIndex() <= kLastValue;
    bool isLeastBest = first->GetIndex() == kUnitsLost || first->GetIndex() == kBuildingsLost;

    bar->SetStringTableID(first->GetStringTableID());
    *bar->GetGEText() = *first->GetGEText();

    U32 value = graph.GetSeries(player - 1).GetMaxY();

    if (text.GetLength() > 0)
        shown = text;
    else
        sprintf(shown, "%d", value);
    bar->SetText(shown, NULL);

    U32 starIndex = bar->GetIndex() + kGoldStar - kValue + 1;
    UIBitmap *star = dynamic_cast<UIBitmap *>(form->GetControl(starIndex));

    if (star != NULL)
        star->SetDisplayMode(kDisplayHidden);
    if (!isEpoch) {
        if ((!isLeastBest && value == graph.GetMaxY() && value != 0) || (isLeastBest && value == graph.GetMinY())) {
            UIBitmap *firstStar = dynamic_cast<UIBitmap *>(form->GetControl(kGoldStar));

            if (firstStar != NULL) {
                U32 id = firstStar->GetId() + bar->GetIndex() - kValue + 1;

                starRectangle.Copy(firstStar->GetRectangle());
                ownRectangle.Copy(GERectangle(GE2DPoint(rectangle.GetLeft(), rectangle.GetTop()),
                                              GE2DPoint(rectangle.GetLeft() + bar->GetRectangle().GetHeight(),
                                                        rectangle.GetTop() + bar->GetRectangle().GetHeight())));
                if (star == NULL) {
                    GETexture *texture;
                    {
                        UString name("textures\\gold star");

                        texture = gTextureManager->LoadTexture(name, description);
                    }

                    texture->SetStageAlphaMode(kStageModulate, kAllStages);
                    texture->SetStageColorMode(kStageModulate, kAllStages);
                    texture->SetStageMinFilterMode(kFilterLinear, kAllStages);
                    texture->SetStageMagFilterMode(kFilterLinear, kAllStages);
                    texture->SetStageMipFilterMode(kFilterLinear, kAllStages);
                    texture->SetStageMipMapBias(0.0f, kAllStages);
                    texture->SetStageTextureAddressingMode(kAddressingClamp, kAllStages);

                    GEBitmap *bitmap = new GEBitmap;

                    bitmap->SetTexture(texture, form->GetManager()->GetScreen());
                    bitmap->ComputeStretchedCoordsAndScale(starRectangle, starRectangle,
                                                           GERectangle(0.0f, 0.0f, 32.0f, 32.0f),
                                                           form->GetManager()->GetScreen());
                    star = new UIBitmap(id, bitmap, starRectangle, form, starIndex);
                    form->AddControl(star, group);
                    DAT_00941378.push_back(star->GetIndex());
                    DAT_00941368.push_back(group);
                    bitmap->Dereference();
                }
                star->SetRectangle(ownRectangle);
                star->SetDisplayMode(kDisplayShown);
            }
        }
        bar->SetBgOpacity(0.38f);
        bar->SetStatusBarOpacity(0.38f);
        bar->SetRange(0, graph.GetMaxY());
        bar->SetCurrentRangeValue(value);
    } else {
        bar->SetBgOpacity(first->GetBgOpacity());
        bar->SetStatusBarOpacity(first->GetBgOpacity());
        bar->SetRange(0, 1);
        bar->SetCurrentRangeValue(1);
    }
    bar->SetStatusBarColor(color);
    bar->SetDisplayMode(kDisplayShown);
}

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
            manager->mCampaignName = name;
            manager->mRequiredCivilization = campaign->FUN_00672f98();
            manager->mDescription = campaign->FUN_00672f86();
            if (_mbsicmp((const unsigned char *)(const char *)name, (const unsigned char *)(const char *)DAT_00913ae8) != 0
                && _mbsicmp((const unsigned char *)(const char *)name, (const unsigned char *)(const char *)DAT_00913ad0) != 0)
                manager->mIsLearning = false;
            else
                manager->mIsLearning = true;
            campaigns->SetFormOpenEvent(new EEUIECSSEFormOpen);         // docs/BUGS.md
            campaigns->SetFormCloseEvent(new EEUIECSSEFormClose);
            gUserInterfaceThread->FUN_00661e5d(campaigns);
        } else {
            SetText(manager->mCampaignName, "");
            SetText(manager->mRequiredCivilization, "");
            SetText(manager->mDescription, "");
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

S32 EEUIEPGSEOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    Class_00532ba5 result;
    UString pattern;
    FSFileSpec directory;
    FSFileSpec file;
    GETextureDescription description;
    GERectangle rectangle;

    description.mPixelDepth = 16;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mMipLevelsToDrop = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;

    UILayoutUtility layout;
    UString number;
    U32 personCount = 0;
    U32 computerCount = 0;

    DAT_00941388 = 0;
    DAT_00941378.clear();
    DAT_00941368.clear();
    form->SetFormManager(new EEPGSFormManager);
    FUN_005d2a97(form);
    FUN_005d3c95(form);
    FUN_005d3d70(form);
    DAT_00941330.mPlayers.resize(EEWorld::DAT_00918300.mUnknownd8.mUnknown0.size() - 1);
    for (U32 player = 1; player < EEWorld::DAT_00918300.mUnknownd8.mUnknown0.size(); player++) {
        bool isPerson;

        result = EEWorld::DAT_00918300.mUnknownd8.GetPlayer(player);
        if (result.mUnknown362) {
            personCount++;
            isPerson = true;
        } else {
            computerCount++;
            isPerson = false;
        }
        DAT_00941330.mPlayers[player - 1].mName = result.mUnknown304;
        DAT_00941330.mPlayers[player - 1].mGame = EEWorld::DAT_00918300.mUnknownd8.mUnknown24;
        DAT_00941330.mPlayers[player - 1].mResult = result.mUnknown324;
        DAT_00941330.mPlayers[player - 1].mIsPerson = result.mUnknown362;
        if (!isPerson) {
            sprintf(number, "%.2d", computerCount);
            DAT_00941330.mPlayers[player - 1].mName += (const char *)number;
        }
        FUN_005d4d29(form, result.mUnknown304, result.mUnknown318, player);
        FUN_005d459c(form, result.mUnknown318, player);
        FUN_005d46d2(form, result.mUnknown318, player);
        FUN_005d22ac(form, result.mUnknown318, player);
        FUN_005d4b02(form, result.mUnknown318, player);
        FUN_005d47bb(form, result.mUnknown318, player);
        FUN_005d4c76(form, result.mUnknown318, player);
    }
    DAT_00941330.mGame = EEWorld::DAT_00918300.mUnknownd8.mUnknown24;
    DAT_00941330.mPlayerCount = EEWorld::DAT_00918300.mUnknownd8.mUnknown0.size() - 1;
    DAT_00941330.mPersonCount = personCount;
    DAT_00941330.mTime = EEWorld::DAT_00918300.mUnknownd8.mUnknown2c;
    if (EEWorld::DAT_00918300.mUnknownd8.mUnknown35 && personCount > 1
        && EEWorld::DAT_00918300.mUnknownd8.GetOwnPlayer().mUnknown360 == -2)
        DAT_00941330.Send();
    result = EEWorld::DAT_00918300.mUnknownd8.GetOwnPlayer();

    U32 state = result.mUnknown324;

    if (state == 1) {
        form->GetBackgroundByID(kBackgroundVictory)->SetVisibility(true);
        form->GetBackgroundByID(kBackgroundDefeat)->SetVisibility(false);
    } else {
        form->GetBackgroundByID(kBackgroundVictory)->SetVisibility(false);
        form->GetBackgroundByID(kBackgroundDefeat)->SetVisibility(true);
    }

    UIBackground *background = form->GetBackgroundByID(kBackgroundPicture);

    if (background != NULL)
        form->RemoveBackground(background);
    if (DAT_00918ea8.mValues.mTakeEndGameScreenshots && (state == 1 || state == 2)) {
        TMTime time;

        TMGetTimeOfDay(time);
        sprintf(pattern, "EEPostGame-%u-%u-%u-???.jpg", time.mMonth + 1, time.mDay, time.mYear);
        directory.SetVolume(gStartupVolume);
        directory.SetDirectory(gStartupDirectory);
        if (directory.GetFirstFile(pattern, file) == keseOK) {
            while (directory.GetNextFile(file) == keseOK) {
            }
            form->LockDrawBackground();
            background = new EEUIBMapBackground(kBackgroundPicture, file.GetFile(), description, rectangle, layout, form, 3,
                                                0, 0, true);
            background->Open();
            background->LoadBackground();
            form->UnlockDrawBackground();
        }
    }

    U32 tab = DAT_00919440 + kSummaryTab - 1;

    if (tab < kSummaryTab)
        tab = kSummaryTab;
    if (tab > kMiscellaneousTab)
        tab = kMiscellaneousTab;
    if (tab == kEconomyTab && EEWorld::DAT_00918300.mUnknownd8.mUnknown36)
        tab = kSummaryTab;
    ((UIRadioButton *)form->GetControl(tab))->Check();
    EEUISCIFormManager::FUN_005d6904()->FUN_005d6899();
    SPEND(10, DAT_00941368.size());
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

    for (i = 1; i < 17; i++) {
        UIControl *name = form->GetControl(kPlayerName - 1 + i);
        UIControl *checkBox = form->GetControl(kPlayerCheckBox - 1 + i);
        UIControl *team = form->GetControl(kPlayerTeam - 1 + i);

        name->SetDisplayMode(kDisplayHidden);
        checkBox->SetDisplayMode(kDisplayHidden);
        team->SetDisplayMode(kDisplayHidden);
    }
    for (i = kValue; i <= kLastValue; i++) {
        UIBitmap *star = dynamic_cast<UIBitmap *>(form->GetControl(i + kGoldStar - kValue));
        UIStatusBar *bar = dynamic_cast<UIStatusBar *>(form->GetControl(i));

        if (bar != NULL)
            bar->SetDisplayMode(kDisplayHidden);
        if (star != NULL)
            star->SetDisplayMode(kDisplayHidden);
    }
    for (i = kEpochTitle; i <= kLastEpochTitle; i++) {
        if (form->GetControl(i) != NULL)
            form->GetControl(i)->SetDisplayMode(kDisplayHidden);
    }
}

static void FUN_005d3d70(UIForm *form)
{
    UGraph changed;
    UGraph graph;
    UGraph military;
    UGraph citizens;
    UGraphSeries series;
    UWideString name;
    UWideString label;
    UWideString title;
    UWideString text;
    Class_00532ba5 result;
    U32 lastEpoch = 0;
    U32 firstEpoch = kEpochCount;
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);
    EEPGSFormManager *manager = (EEPGSFormManager *)form->GetFormManager();
    U32 player;

    for (player = 1; player < EEWorld::DAT_00918300.mUnknownd8.mUnknown0.size(); player++) {
        result = EEWorld::DAT_00918300.mUnknownd8.GetPlayer(player);

        float seconds = result.mUnknown32c * 0.001f;
        S32 collected = 0;
        S32 left = 0;
        S32 start = 0;
        S32 tributes = 0;
        U32 unknown21 = 0;
        U32 unknown20 = 0;

        for (U32 kind = 1; kind < kNumStatisticsGraphs; kind++) {
            if (kind == kStatisticEpoch) {
                if (result.mStatistics.FUN_0055dcc5(kStatisticEpoch) > lastEpoch)
                    lastEpoch = result.mStatistics.FUN_0055dcc5(kStatisticEpoch);

                U32 first;

                if (result.mStatistics.GetStatistic(kStatisticEpoch).mValues.size() <= 1)
                    first = 0;
                else
                    first = result.mStatistics.GetStatistic(kStatisticEpoch).mValues[1].mValue;
                if (first < firstEpoch)
                    firstEpoch = first;
            }
            if (kind == kStatisticTributeReceived)
                tributes = result.mStatistics.FUN_0055dcc5(kStatisticTributeReceived);
            if (kind == 20)
                unknown20 = result.mStatistics.FUN_0055dcc5(20);
            if (kind == 21)
                unknown21 = result.mStatistics.FUN_0055dcc5(21);
            if (kind >= 7 && kind <= 11) {
                switch (kind) {
                case 7:
                    collected += result.mStatistics.FUN_0055dcc5(7);
                    left += result.mUnknown330[2];
                    start += EEStartingResources::FUN_00526bc1(EEWorld::DAT_00918300.mOptions.mStartingResources)->mResources[0];
                    break;
                case 8:
                    collected += result.mStatistics.FUN_0055dcc5(8);
                    left += result.mUnknown330[3];
                    start += EEStartingResources::FUN_00526bc1(EEWorld::DAT_00918300.mOptions.mStartingResources)->mResources[1];
                    break;
                case 9:
                    collected += result.mStatistics.FUN_0055dcc5(9);
                    left += result.mUnknown330[5];
                    start += EEStartingResources::FUN_00526bc1(EEWorld::DAT_00918300.mOptions.mStartingResources)->mResources[3];
                    break;
                case 10:
                    collected += result.mStatistics.FUN_0055dcc5(10);
                    left += result.mUnknown330[4];
                    start += EEStartingResources::FUN_00526bc1(EEWorld::DAT_00918300.mOptions.mStartingResources)->mResources[2];
                    break;
                case 11:
                    collected += result.mStatistics.FUN_0055dcc5(11);
                    left += result.mUnknown330[6];
                    start += EEStartingResources::FUN_00526bc1(EEWorld::DAT_00918300.mOptions.mStartingResources)->mResources[4];
                    break;
                }
            }
            // a statistic's values are drawn as points, (value, time)
            lines->FUN_0065eee5((const std::vector<U2DPoint<S32> > &)result.mStatistics.GetStatistic(kind).mValues, kind,
                                result.mUnknown318);
            graph = lines->FUN_0065f036(kind);
            gResource->GetString(kStringGraph + kind, name);
            gResource->GetString(kStringGraphTitle, label);
            sprintf(title, "%s %s", (const char *)name, (const char *)label);
            graph.SetTitle(title);
            gResource->GetString(kStringGraphX, label);
            graph.SetYLabel(name);
            graph.SetXLabel(label);
            graph.PruneGraph();
            lines->FUN_0065f01b(graph, kind);
        }
        collected += tributes;
        series.ClearAllDataPoints();
        U2DPoint<S32> collectedPoint;
        collectedPoint.SetXY(0, collected);
        series.AddDataPoint(collectedPoint);
        manager->mCollected.AddSeries(series);
        series.ClearAllDataPoints();
        U2DPoint<S32> spentPoint;
        S32 spent = start - left + collected;

        if (spent <= 0)
            spent = 0;
        spentPoint.SetXY(0, spent);
        series.AddDataPoint(spentPoint);
        manager->mSpent.AddSeries(series);
        series.ClearAllDataPoints();
        U2DPoint<S32> efficiencyPoint;
        efficiencyPoint.SetXY(0, (S32)((unknown20 * 3.0f + unknown21) * 1000.0f / seconds + 0.5f));
        series.AddDataPoint(efficiencyPoint);
        manager->mEfficiency.AddSeries(series);
        series.ClearAllDataPoints();
        U2DPoint<S32> point;
        point.SetXY(0, result.mUnknown34c);
        series.AddDataPoint(point);
        manager->mPoints.AddSeries(series);
        series.ClearAllDataPoints();
        U2DPoint<S32> resourcePoint;
        resourcePoint.SetXY(0, result.mUnknown350);
        series.AddDataPoint(resourcePoint);
        manager->mResourcePoints.AddSeries(series);
        series.ClearAllDataPoints();
        U2DPoint<S32> epochPoint;
        epochPoint.SetXY(0, result.mUnknown354);
        series.AddDataPoint(epochPoint);
        manager->mEpochPoints.AddSeries(series);
        series.ClearAllDataPoints();
        U2DPoint<S32> fightingPoint;
        fightingPoint.SetXY(0, result.mUnknown358);
        series.AddDataPoint(fightingPoint);
        manager->mFightingPoints.AddSeries(series);
        series.ClearAllDataPoints();
        U2DPoint<S32> societyPoint;
        societyPoint.SetXY(0, result.mUnknown35c);
        series.AddDataPoint(societyPoint);
        manager->mSocietyPoints.AddSeries(series);
    }

    // the last graph is the sum of citizens and units
    graph = lines->FUN_0065f036(23);
    graph.ClearAllSeries();
    military = lines->FUN_0065f036(kStatisticMilitary);
    citizens = lines->FUN_0065f036(kStatisticCitizens);
    citizens.CombineGraph(military, graph);
    changed = graph;
    changed.ClearAllSeries();
    for (player = 1; player < EEWorld::DAT_00918300.mUnknownd8.mUnknown0.size(); player++) {
        result = EEWorld::DAT_00918300.mUnknownd8.GetPlayer(player);
        series.ClearAllDataPoints();
        series = graph.GetSeries(player - 1);
        series.SetColor(result.mUnknown318);
        changed.AddSeries(series);
    }
    lines->FUN_0065f01b(changed, 23);
    manager->mFirstEpoch = firstEpoch;
    manager->mLastEpoch = lastEpoch;
    lines->SetLabelYAxis(false);
    lines->SetLabelXAxis(true);
    lines->FUN_0065eff0(23);
    SPEND(1, DAT_00941368.size());
}

// One player's row of the table with the units and buildings
static void FUN_005d459c(UIForm *form, const GEColor &color, U32 player)
{
    UGraph graph;
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);

    for (U32 i = 0; i < 6; i++) {
        UIStatusBar *bar = (UIStatusBar *)form->GetControl(kMilitaryValue + i * 16);

        if (bar != NULL) {
            switch (i) {
            case 0:
                graph = lines->FUN_0065f036(3);
                DAT_00941330.mPlayers[player - 1].mUnitsKilled = graph.GetSeries(player - 1).GetMaxY();
                break;
            case 1:
                graph = lines->FUN_0065f036(4);
                DAT_00941330.mPlayers[player - 1].mUnitsLost = graph.GetSeries(player - 1).GetMaxY();
                break;
            case 2:
                graph = lines->FUN_0065f036(2);
                break;
            case 3:
                graph = lines->FUN_0065f036(1);
                break;
            case 4:
                graph = lines->FUN_0065f036(5);
                break;
            case 5:
                graph = lines->FUN_0065f036(kStatisticMilitary);
                break;
            }
            FUN_005d23e7(form, bar, graph, color, player, 3, UWideString());
        }
    }
}

// Of the one with the resources
static void FUN_005d46d2(UIForm *form, const GEColor &color, U32 player)
{
    UGraph graph;
    EEPGSFormManager *manager = (EEPGSFormManager *)form->GetFormManager();
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);

    for (U32 i = 0; i < 7; i++) {
        UIStatusBar *bar = (UIStatusBar *)form->GetControl(kEconomyValue + i * 16);

        if (bar != NULL) {
            switch (i) {
            case 0:
                graph = lines->FUN_0065f036(7);
                break;
            case 1:
                graph = lines->FUN_0065f036(8);
                break;
            case 2:
                graph = lines->FUN_0065f036(9);
                break;
            case 3:
                graph = lines->FUN_0065f036(10);
                break;
            case 4:
                graph = lines->FUN_0065f036(11);
                break;
            case 5:
                graph = manager->mCollected;
                break;
            case 6:
                graph = manager->mSpent;
                break;
            }
            FUN_005d23e7(form, bar, graph, color, player, 4, UWideString());
        }
    }
}

// Of the one with the epochs: when the player reached each, in columns from the first epoch to the last
static void FUN_005d47bb(UIForm *form, const GEColor &color, U32 player)
{
    UGraph graph;
    UGraphSeries series;
    UWideString text;
    UIManager *manager = form->GetManager();
#ifdef PORT
    GEWindow *window = manager->GetRasterizer()->GetWindow(manager->GetScreen());
    U32 excess = LookGetExcess(window->GetWidth(), window->GetHeight());
    float scale = (float)(window->GetWidth() - excess) / form->GetDesignedWidth();
    float left = scale * 250.0f + excess / 2;
#else
    float scale = (KEPT)manager->GetRasterizer()->GetWindow(manager->GetScreen())->GetWidth() / form->GetDesignedWidth();
    float left = scale * 250.0f;
#endif
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);

    graph = lines->FUN_0065f036(kStatisticEpoch);

    EEPGSFormManager *statistics = (EEPGSFormManager *)form->GetFormManager();
    U32 firstEpoch = statistics->mFirstEpoch;
    U32 epochCount = statistics->mLastEpoch - firstEpoch + 1;
#ifdef PORT
    KEPT right = scale * 945.0f + excess / 2;
#else
    KEPT right = scale * 945.0f;
#endif
    float width = (right - left) / epochCount;

    for (U32 i = 0; i < epochCount; i++) {
        UIStatusBar *bar = (UIStatusBar *)form->GetControl(kEpochValue + (firstEpoch + i) * 16);
        UIControl *title = form->GetControl(kEpochTitle + firstEpoch + i);
        GERectangle rectangle;

        gResource->GetString(kStringNoEpoch, text);
        if (bar != NULL) {
            if (graph.GetSeriesCount() > player - 1) {
                series = graph.GetSeries(player - 1);
                for (U32 j = 0; j < series.GetDataPointCount(); j++) {
                    if (series.GetDataPoint(j).GetY() == firstEpoch + i) {
                        U32 time = series.GetDataPoint(j).GetX();
                        U32 hours = time >= 3600000 ? time / 3600000 : 0;
                        U32 minutes = time >= 60000 ? (time - hours * 3600000) / 60000 : 0;
                        U32 seconds = (time - hours * 3600000 - minutes * 60000) / 1000;

                        sprintf(text, "%d:%.2d:%.2d", hours, minutes, seconds);
                    }
                }
            }

            rectangle.Copy(bar->GetRectangle());
            bar->SetRectangle(GERectangle(GE2DPoint(i * width + left, rectangle.GetTop()),
                                          GE2DPoint((i + 1) * width + left, rectangle.GetBottom())));
            FUN_005d23e7(form, bar, graph, color, player, 5, text);
        }
        if (title != NULL) {
            rectangle.Copy(title->GetRectangle());
            title->SetRectangle(GERectangle(GE2DPoint(i * width + left, rectangle.GetTop()),
                                          GE2DPoint((i + 1) * width + left, rectangle.GetBottom())));
            title->SetDisplayMode(kDisplayShown);
        }
    }
}

// Of the one with what is left
static void FUN_005d4b02(UIForm *form, const GEColor &color, U32 player)
{
    UGraph graph;
    UWideString text;
    Class_00532ba5 result = EEWorld::DAT_00918300.mUnknownd8.GetPlayer(player);
    S32 tileCount = EEWorld::DAT_00918300.mUnknownd8.mUnknown30;
    float seen = (KEPT)result.mStatistics.FUN_0055dcd3(kStatisticTilesSeen) / tileCount * 100.0f;
    EEUIPGSLineGraph *lines = (EEUIPGSLineGraph *)form->GetControl(kGraph);
    EEPGSFormManager *manager = (EEPGSFormManager *)form->GetFormManager();

    for (U32 i = 0; i < 4; i++) {
        UIStatusBar *bar = (UIStatusBar *)form->GetControl(kMiscellaneousValue + i * 16);

        text = UWideString();
        if (bar != NULL) {
            switch (i) {
            case 0:
                sprintf(text, "%d%%", (U32)(seen + 0.5f));
                graph = lines->FUN_0065f036(kStatisticTilesSeen);
                break;
            case 1:
                graph = lines->FUN_0065f036(20);
                break;
            case 2:
                graph = lines->FUN_0065f036(21);
                break;
            case 3:
                graph = manager->mEfficiency;
                break;
            }
            FUN_005d23e7(form, bar, graph, color, player, 7, text);
        }
    }
    SPEND(3, text.GetLength());
}

// Of the summary
static void FUN_005d4c76(UIForm *form, const GEColor &color, U32 player)
{
    UGraph graph;
    EEPGSFormManager *manager = (EEPGSFormManager *)form->GetFormManager();

    for (U32 i = 0; i < 4; i++) {
        UIStatusBar *bar = (UIStatusBar *)form->GetControl(kSummaryValue + i * 16);

        if (bar != NULL) {
            switch (i) {
            case 0:
                graph = manager->mFightingPoints;
                break;
            case 1:
                graph = manager->mResourcePoints;
                break;
            case 2:
                graph = manager->mEpochPoints;
                break;
            case 3:
                graph = manager->mSocietyPoints;
                break;
            }
            FUN_005d23e7(form, bar, graph, color, player, 1, UWideString());
        }
    }
}

// Shows a player's name, team and check box
static void FUN_005d4d29(UIForm *form, const UWideString &name, const GEColor &color, U32 player)
{
    Class_00532ba5 result = EEWorld::DAT_00918300.mUnknownd8.GetPlayer(player);
    UITextLabel *label = (UITextLabel *)form->GetControl(kPlayerName - 1 + player);
    UIControl *checkBox = form->GetControl(kPlayerCheckBox - 1 + player);
    UITextLabel *team = (UITextLabel *)form->GetControl(kPlayerTeam - 1 + player);

    label->SetText(name);
    label->SetBgColor(color);
    if (result.mUnknown328 > 0) {
        team->SetText(result.mUnknown328);
        team->SetDisplayMode(kDisplayShown);
        team->SetDirty(true);
    }
    label->SetDisplayMode(kDisplayShown);
    checkBox->SetDisplayMode(kDisplayShown);
    label->SetDirty(true);
    checkBox->SetDirty(true);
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


