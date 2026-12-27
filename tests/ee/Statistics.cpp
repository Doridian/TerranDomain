// The statistics after a game: hiding the tabs, and placing them without the economy's
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#define protected public
#include "../../src/lle/UIControl.h"
#include "../../src/lle/UIEntityGroup.h"
#include "../../src/lle/UIForm.h"
#undef private
#undef protected

static Test *sStatistics;
static Made<UIControl> sTabs[48];

static void PutTab(const char *what, void *control)
{
    S32 i;

    for (i = 0; i < 48 && (void *)(UIControl *)sTabs[i] != control; i++)
        ;
    sStatistics->Put(what);
    sStatistics->Put(i);
}

static void __fastcall TakeOpacity(void *control, int, float opacity)
{
    PutTab("opacity", control);
    sStatistics->Put(opacity);
}

static void __fastcall TakeDirty(void *control, int, bool isDirty)
{
    PutTab("dirty", control);
    sStatistics->Put(isDirty);
}

static void __fastcall TakeMode(void *control, int, U32 mode)
{
    PutTab("mode", control);
    sStatistics->Put(mode);
}

static void __fastcall TakeRectangle(UIControl *control, int, const GERectangle &rectangle)
{
    PutTab("rectangle", control);
    sStatistics->Put(&rectangle, sizeof(rectangle));
    control->mRectangle = rectangle;
}

DIFFTEST(PlacesOfTabs, "FUN_005d2a97")
{
    static Made<UIForm> sForm;
    static UIControl *sControls[48];
    static UIEntityGroup sGroups[9];
    static UIEntityGroup *sPointers[9];
    static U32 sFunctions[64];
    void (*hide)(UIForm *);
    S32 i;

    t.Function(hide);
    sStatistics = &t;
    sFunctions[24] = (U32)TakeOpacity;
    sFunctions[25] = (U32)TakeDirty;
    sFunctions[26] = (U32)TakeMode;
    sFunctions[28] = (U32)TakeRectangle;
    for (i = 0; i < 48; i++) {
        sControls[i] = sTabs[i];
        *(U32 **)(UIControl *)sTabs[i] = sFunctions;
    }
    for (i = 0; i < 9; i++)
        sPointers[i] = &sGroups[i];
    sForm->mControls = sControls;
    sForm->mEntityGroups = sPointers;
    while (t.Case(200)) {
        for (i = 0; i < 48; i++)
            sTabs[i]->mRectangle = GERectangle(t.RandomFloat(), t.RandomFloat(), t.RandomFloat(), t.RandomFloat());
        for (i = 0; i < 9; i++)
            sGroups[i].mIsDisabled = 0;
        EEWorld::DAT_00918300.mUnknownd8.mUnknown36 = t.OneIn(2);
        hide(sForm);
        for (i = 0; i < 9; i++)
            t.Put(sGroups[i].mIsDisabled);
    }
}
