// EEUIManager's events: each number's class and what it holds, for those of its functions that don't match
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#define protected public
#include "../../src/lle/UIEvent.h"
#include "../../src/lle/UIForm.h"
#include "../../src/ee/EEUIManager.h"
#undef private
#undef protected

// the class's name, from its type: the vtables aren't at the same addresses
static const char *ClassOf(void *object)
{
    U32 *table = *(U32 **)object;
    U32 *locator = (U32 *)table[-1];
    return (const char *)(locator[3] + 8);
}

// what a class of its own holds; how much is allocated is counted anyway
static void PutRest(Test &t, U32 *event)
{
    const char *name = ClassOf(event);

    if (strstr(name, "IncrementRallyTimer") != NULL)
        t.Put(*(unsigned char *)&event[3]);
    else if (strstr(name, "FormationChange") != NULL || strstr(name, "UnitBehavior") != NULL)
        t.Put(event[3]);
    else if (strstr(name, "HKUnitSelection") != NULL) {
        t.Put(event[3]);
        t.Put(((bool *)event)[0x10]);
        t.Put(((bool *)event)[0x11]);
    }
}

static void PutEvents(Test &t)
{
    static Made<EEUIManager> sManager;
    static Made<UIForm> sForm;
    UIEvent *(*make)(void *, U32);

    t.Function(make);
    while (t.Case(400)) {
        U32 id = t.GetCase() - 1;
        UIEvent *event;

        sForm->mManager = sManager;
        event = make(sForm, id);
        if (event == NULL) {
            t.Put("none");
            continue;
        }
        t.Put(ClassOf(event));
        t.Put(event->mReferenceCount);
        t.Put(event->mInitializeCount);
        PutRest(t, (U32 *)event);
        delete event;
    }
}

DIFFTEST(EventsOfSettings, "FUN_00659f31") { PutEvents(t); }
DIFFTEST(EventsOfForms, "FUN_0065a1a5") { PutEvents(t); }
DIFFTEST(EventsOfCivilizations, "FUN_0065ac0d") { PutEvents(t); }
DIFFTEST(EventsOfMainForm, "FUN_0065af3a") { PutEvents(t); }

// those that also hold a control or a form, and the names of files
DIFFTEST(EventsOfFiles, "FUN_0065a46d")
{
    static Made<EEUIManager> sManager;
    static Made<UIForm> sForm;
    static UIControl *sControls[5];
    UIEvent *(*make)(UIForm *, U32);

    t.Function(make);
    sForm->mManager = sManager;
    sForm->mControls = sControls;
    sControls[4] = (UIControl *)4;                  // these three are only passed on
    sManager->mUnknown12c = (EEUIFMainGame *)5;
    sManager->mUnknown130 = (EEUIFScenarioEditor *)6;
    gUIManager = sManager;
    while (t.Case(2000)) {
        sManager->mUnknown13c = t.OneIn(2);
        EEWorld::DAT_00918300.mUnknownb97 = t.OneIn(2);
        UIEvent *event = make(sForm, t.Random(9, 22));

        if (event == NULL) {
            t.Put("none");
            continue;
        }
        const char *name = ClassOf(event);
        U32 *fields = (U32 *)event;

        t.Put(name);
        t.Put(event->mReferenceCount);
        t.Put(event->mInitializeCount);
        if (strstr(name, "DeleteFile") != NULL || strstr(name, "EEUIECancel") != NULL)
            t.Put(fields[3]);
        else if (strstr(name, "LoadFile") != NULL || strstr(name, "SaveFile") != NULL) {
            t.Put((const char *)*(UString *)&fields[3]);
            t.Put((const char *)*(UString *)&fields[7]);
            t.Put(fields[11]);
        }
        delete event;
    }
}
