// The game's own controls: which of them the interface's database makes, and with what, and a line of the chat as it
// is copied for the graphics' thread. The engine's part and the controls' constructors are stood in for.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/lle/GEText.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GEWindow.h"
#include "../../src/lle/TMTimer.h"
#include "../../src/lle/UIControlsTable.h"
#include "../../src/lle/UIForm.h"
#include "../../src/ee/EEUICChatLine.h"
#include "../../src/ee/EEUIFMainGame.h"
#include "../../src/ee/EEUIManager.h"
#undef private
#undef protected

static Made<EEUICChatLine> sLine;
static Made<GEText> sTexts[4];
static Made<TMPoll> sPoll;
static Virtuals sLineVirtuals;
static U32 sTimeLeft;

static void ByLibrary(const char *mangled, void *by)
{
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), mangled), by);
}

static S32 WhichText(const void *text) { return (Made<GEText> *)text - sTexts; }

static void __fastcall CopyText(GEText *text, int, const GEText &other)
{
    sTest->Put("text");
    sTest->Put(WhichText(text));
    sTest->Put(WhichText(&other));
}

static void __fastcall BackRectangle(UIControl *, int, const GERectangle &rectangle)
{
    sTest->Put("behind");
    sTest->Put(&rectangle, sizeof(rectangle));
}

static U32 __fastcall TimeLeft(const TMPoll *) { return sTimeLeft; }

DIFFTEST(ChatLineCopy, "EEUICChatLine::CopyData")
{
    S32 (EEUICChatLine::*copy)();
    S32 i;

    t.Function(copy);
    sTest = &t;
    sLineVirtuals.Fill(Watch("another of the line", ":v"));
    sLineVirtuals.Set(0x60 / 4, Watch("opacity", "f:v"));
    sLineVirtuals.Set(0x68 / 4, Watch("mode", "i:v"));
    ByLibrary("??4GEText@@QAEXABV0@@Z", CopyText);
    ByLibrary("?Poll@TMPoll@@QAEKXZ", Watch("poll", ":r"));
    ByLibrary("?GetTimeLeft@TMPoll@@QBEKXZ", TimeLeft);
    ByLibrary("?SetBgRectangle@UIControl@@IAEXABVGERectangle@@@Z", BackRectangle);
    ByLibrary("?CopyData@UIControl@@UAEJXZ", Watch("the control's", ":r"));
    while (t.Case(5000)) {
        sLine.Clear();
        sLineVirtuals.Give((U32 *)(EEUICChatLine *)sLine);
        for (i = 0x18 / 4; i < 0x38 / 4; i++)
            ((float *)(EEUICChatLine *)sLine)[i] = t.RandomFloat(-20.0f, 1600.0f);
        for (i = 0; i < 4; i++) {
            sTexts[i].Clear();
            sTexts[i]->mTextExtent.SetRight(t.RandomFloat(0.0f, 500.0f));
            ((U32 *)&sTexts[i]->mText)[3] = t.OneIn(3) ? 0 : t.Random(1, 40);      // the length
        }
        sPoll.Clear();
        ((unsigned char *)(TMPoll *)sPoll)[0x19] = 1;                              // it runs
        sLine->mPoll = sPoll;
        sLine->mName = sTexts[0];
        sLine->mText = sTexts[1];
        sLine->mCopiedName = sTexts[2];
        sLine->mCopiedText = sTexts[3];
        sLine->mBackgroundOpacity = t.RandomFloat(0.0f, 1.0f);
        sLine->mUnknownc8 = t.OneIn(3) ? 0 : t.Random(1, 300);
        sLine->mIsShown = t.OneIn(2);
        sTimeLeft = t.Random(0, 3);
        t.Put((sLine->*copy)());
        t.Put(&sLine->mTextRectangle, sizeof(GERectangle));
        t.Put(sLine->mIsShown);
        t.Put(&sTexts[2]->mLocation, sizeof(GE2DPoint));
        t.Put(&sTexts[3]->mLocation, sizeof(GE2DPoint));
        t.Put(((unsigned char *)(TMPoll *)sPoll)[0x19]);
    }
}

static Made<EEUIManager> sManager;
static Made<EEUIFMainGame> sMainForm;
static Made<UIForm> sForm;
static Made<UIControlsTable> sTable;
static Made<GERasterizer> sRasterizer;
static Made<GEWindow> sWindow;
static U32 sScreens[3][sizeof(GERasterizer::Screen) / 4 + 1];
static GERasterizer::Screen *sScreenPointers[3];

static UIForm *__fastcall FormByID(const UIManager *, int, U32 id)
{
    sTest->Put("form");
    sTest->Put(id);
    return sForm;
}

static void __fastcall Place(const UILayoutUtility *layout, int, const GERectangle &whole, GERectangle &place, bool isExclusive)
{
    sTest->Put("place");
    sTest->Put((U32)layout);
    sTest->Put(&whole, sizeof(whole));
    sTest->Put(isExclusive);
    place = GERectangle(sTest->RandomFloat(0.0f, 400.0f), sTest->RandomFloat(0.0f, 300.0f),
                        sTest->RandomFloat(400.0f, 1600.0f), sTest->RandomFloat(300.0f, 1200.0f));
}

DIFFTEST(OwnControls, "EEUIManager::CreateUserDefinedControl")
{
    // what each type's constructor is given: this isn't written down
    static const char *const kMade[][2] = {
        { "EEUIMiniMap::EEUIMiniMap", "qiiii:h" },
        { "EEUIFMGStatusButton::EEUIFMGStatusButton", "iqi:h" },
        { "EEUIFMGErrorLog::EEUIFMGErrorLog", "qiipii:h" },
        { "EEUIFMGAttribute::EEUIFMGAttribute", "iiqiicbi:h" },
        { "EEUIFMGStatusBar::EEUIFMGStatusBar", "iiiiiqibb:h" },
        { "EEUICSelectUnits::EEUICSelectUnits", "iiiii:h" },
        { "EEUICCommandUnits::EEUICCommandUnits", "iiii:h" },
        { "EEUICPortrait::EEUICPortrait", "iqiib:h" },
        { "EEUICChatLine::EEUICChatLine", "qii:h" },
        { "EECBUIListBox::EECBUIListBox", "iipiqiiib:h" },
        { "EEUICWonNetRoomsBox::EEUICWonNetRoomsBox", "iixiiiii:h" },
        { "EEUICWonNetGamesBox::EEUICWonNetGamesBox", "iixiiiii:h" },
        { "EEUICWonNetStatBox::EEUICWonNetStatBox", "iixiiiii:h" },
        { "EEUIBSavedGroup::EEUIBSavedGroup", "iqi:h" },
        { "EEUICUnitIconBar::EEUICUnitIconBar", "iqi:h" },
        { "EEUIPGSLineGraph::EEUIPGSLineGraph", "iqiii:h" },
        { "EEUICPing::EEUICPing", "ixii:h" }
    };
    UIControl *(EEUIManager::*create)(UIControlsTable &);
    U32 *table = (U32 *)(UIControlsTable *)sTable;
    U32 i;

    t.Function(create);
    sTest = &t;
    for (i = 0; i < sizeof(kMade) / sizeof(kMade[0]); i++)
        Replace(t, kMade[i][0], Watch(kMade[i][0], kMade[i][1]));
    void *font = Watch("font", "i:v");
    for (i = 0; i < 0x100; i++)
        sMade[i] = (U32)font;
    ByLibrary("?SetFontColor@UIGraph@@QAEXABVGEColor@@@Z", Watch("color", "c:v"));
    ByLibrary("?GetFormByID@UIManager@@QBEPAVUIForm@@K@Z", FormByID);
    ByLibrary("?CalculateRectangle@UILayoutUtility@@QBEXABVGERectangle@@AAV2@_N@Z", Place);
    ByLibrary("?SetupFont@UIControlsTable@@QAEXPAVUIManager@@ABVGERectangle@@_N@Z", Watch("own font", "iqb:v"));
    ByLibrary("?SetupStringArray@UIControlsTable@@QBEXPAVUIManager@@AAV?$vector@VUWideString@@V?$allocator@VUWideString@@@std@@@std@@@Z",
              Watch("strings", "ip:v"));
    for (i = 0; i < 3; i++) {
        sScreenPointers[i] = (GERasterizer::Screen *)sScreens[i];
        sScreenPointers[i]->mWindow = NULL;
    }
    ((U32 *)&sRasterizer->mScreens)[1] = (U32)sScreenPointers;             // the vector's begin and ends
    ((U32 *)&sRasterizer->mScreens)[2] = ((U32 *)&sRasterizer->mScreens)[3] = (U32)(sScreenPointers + 3);
    sManager->mRasterizer = sRasterizer;
    sManager->mUnknown12c = sMainForm;
    while (t.Case(5000)) {
        for (i = 0; i < sizeof(UIControlsTable) / 4; i++)
            table[i] = t.Random(0, 0x7fffffff);
        table[0x110 / 4] = t.Random(998, 1021);
        for (i = 0; i < 3; i++)
            sScreenPointers[i]->mWindow = NULL;
        sManager->mScreen = t.Random(0, 2);
        sScreenPointers[sManager->mScreen]->mWindow = sWindow;
        sWindow->mWidth = t.Random(640, 1600);
        sWindow->mHeight = t.Random(480, 1200);
        sForm->mUseExclusiveCoords = t.OneIn(2);
        sMainForm->mClick = (EEAMouseClick *)t.Random(1, 9999);
        sMainForm->mLasso = (EEALasso *)t.Random(1, 9999);

        gSystem.mFailingNew = table[0x110 / 4] != 1016 && t.OneIn(8);        // a graph is used unchecked

        UIControl *control = (sManager->*create)(*sTable);

        gSystem.mFailingNew = 0;
        t.Put(control != NULL);
        operator delete(control);
    }
}
