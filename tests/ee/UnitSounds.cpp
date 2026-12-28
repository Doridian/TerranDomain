// Units' sounds at the camera: where on the view a place is, how loud and how high
// something there is.
#include "../difftest/Difftest.h"

#include "SmallWorld.h"

#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EERenderObject.h"
#include "../../src/ee/UnitFunctions.h"
#include "../../src/lle/GEViewport.h"

static void PutCamera(Test &t)
{
    GETransformation camera;
    GEViewport *viewports[2];

    camera.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-1.5f, 0.5f), 0.0f);
    float away = t.OneIn(3) ? 25.0f : 0.0f;              // where it fades ahead
    camera.SetPosition(t.RandomFloat(-5.0f - away, 14.0f + away), t.RandomFloat(-5.0f - away, 14.0f + away),
                       t.RandomFloat(0.0f, 20.0f));
    t.Find("DAT_008d2768", viewports[0]);
    t.Find("DAT_00919470", viewports[1]);
    for (S32 i = 0; i < 2; i++) {
        viewports[i]->SetViewRectangle(GERectangle(0.0f, 0.0f, 480.0f, 640.0f));
        viewports[i]->SetOrthographicRectangle(GERectangle(10.0f, -13.0f, -10.0f, 13.0f));
        viewports[i]->SetCamera(camera);
    }
    EEWorld::DAT_00918300.mUnknown1c = camera;
    DAT_00918ea8.mValues.mUnknown5b5 = t.OneIn(4);
}

DIFFTEST(PlaceOnView, "FUN_0053c193")
{
    void (*project)(const GE3DPoint &, GE3DPoint &, float &);

    t.Function(project);
    while (t.Case(20000)) {
        GE3DPoint location(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 3.0f));
        GE3DPoint screen;
        float ahead;

        PutCamera(t);
        if (t.OneIn(10))
            location = EEWorld::DAT_00918300.mUnknown1c.GetPosition();      // nothing ahead
        project(location, screen, ahead);
        t.Put(&screen, sizeof(screen));
        t.Put(ahead);
    }
}

DIFFTEST(SoundAtCamera, "FUN_0062ecd1")
{
    void (*hear)(float, const GE3DPoint &, float *, float *, float *, float);

    t.Function(hear);
    while (t.Case(40000)) {
        float result, pan, pitch;

        MakeWorld(t);
        PutCamera(t);
        GE3DPoint location(t.RandomFloat(-0.5f, 9.5f), t.RandomFloat(-0.5f, 9.5f), t.RandomFloat(0.0f, 3.0f));
        hear(t.RandomFloat(0.0f, 1.0f), location, &result, &pan, &pitch, 4.0f);
        t.Put(result);
        t.Put(pan);
        t.Put(pitch);
    }
}

DIFFTEST(SoundOfFlight, "FUN_0062d22b")
{
    void (*hear)(EEUnit *, EESoundObject *, float *, float *, float *);

    t.Function(hear);
    while (t.Case(20000)) {
        float volume = t.OneIn(5) ? 0.0f : t.RandomFloat(-0.2f, 1.0f);
        float pan = 0.5f;
        float pitch = 1.0f;

        MakeWorld(t);
        PutCamera(t);
        EEComplexUnit *unit = sThings[0];
        GETransformation &location = const_cast<GETransformation &>(unit->GetLocation());
        unit->mComplexUnit = unit;
        unit->mVelocity = t.OneIn(5) ? 0.0f : t.OneIn(5) ? 0.00005f : t.RandomFloat(-1.0f, 12.0f);
        location.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-1.0f, 1.0f), 0.0f);
        location.SetPosition(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f));
        if (t.OneIn(10))
            location.SetPosition(EEWorld::DAT_00918300.mUnknown1c.GetPosition());
        hear(unit, NULL, &volume, &pan, &pitch);
        t.Put(volume);
        t.Put(pan);
        t.Put(pitch);
    }
}
