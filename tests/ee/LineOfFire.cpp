// Whether walls are in the way of a shot. The tiles between the two and what is
// high on them are answered here; where the weapon is, too.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/ModelPoints.h"
#include "../../src/ee/UnitFunctions.h"
#include "../../src/lle/GEModel.h"

typedef std::vector<U2DPoint<S32> > Tiles;

static Virtuals sUnitTable;
static Made<EEGraphicObject> sGraphics[2];
static Made<GEModel> sModels[2];
static GEBoundingBox sBoxes[2][2];
static float sTurretAngles[2][2];
static bool sIsWithoutPoint;             // for the unit's weapon: only without turrets
static ModelPoints_00570597 *sPoints;
static ModelPoint_004d4d8e *sPoint[2];

// a way over the tiles, step by step, most of all from corner to corner
static void __cdecl TilesBetween(S32 x, S32 y, S32 toX, S32 toY, Tiles &tiles, bool first, bool second)
{
    Test &t = *sTest;

    t.Put(x);
    t.Put(y);
    t.Put(toX);
    t.Put(toY);
    t.Put(first);
    t.Put(second);
    for (S32 i = t.Random(0, 5); i > 0; i--) {
        x += t.OneIn(3) ? 0 : t.OneIn(2) ? 1 : -1;
        y += t.OneIn(3) ? 0 : t.OneIn(2) ? 1 : -1;
        tiles.push_back(U2DPoint<S32>(x, y));
    }
    if (t.OneIn(4))
        tiles.push_back(U2DPoint<S32>(toX, toY));
    else if (t.OneIn(2))
        tiles.push_back(U2DPoint<S32>(toX - 1, toY + 1));
}

static U32 __cdecl IsWallHigher(S32 x, S32 y, float height, EEUnit **other, bool isRough)
{
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(height);
    sTest->Put(isRough);
    if (sTest->OneIn(3)) {
        *other = sThings[sTest->Random(0, kThings - 1)];
        return 0xcdcdcd01;
    }
    return 0xcdcdcd00;
}

DIFFTEST(AnyWallBetween, "FUN_00637d65")
{
    bool (*isBetween)(S32, S32, S32, S32, EEUnit **, S32 *, S32 *);
    t.Function(isBetween);
    sTest = &t;
    Replace(t, "FUN_0063379d", (void *)TilesBetween);
    Replace(t, "FUN_00637c09", (void *)IsWallHigher);
    while (t.Case(20000)) {
        EEUnit *between = NULL;
        S32 x = 77;
        S32 y = 78;

        MakeWorld(t);
        t.Put(isBetween(t.Random(-1, 9), t.Random(0, 8), t.Random(0, 8), t.Random(-1, 9), &between, &x, &y));
        t.Put(x);
        t.Put(y);
        PutThing(t, between);
    }
}

static void __fastcall PointOfUnit(ModelPoint_004d4d8e *point, int, U32 frame, const GETransformation &unit, GE3DPoint &location)
{
    sTest->Put("point");
    sTest->Put(point == sPoint[1]);
    sTest->Put(frame);
    sTest->Put(&unit, sizeof(unit));
    location.SetXYZ(1.0f, 2.0f, sTest->RandomFloat(0.0f, 5.0f));
}

static void __fastcall PointOfTurret(ModelPoint_004d4d8e *point, int, U32 frame, const GETransformation &unit,
                                     const GETransformation &turret, GE3DPoint &location)
{
    sTest->Put(&turret, sizeof(turret));
    PointOfUnit(point, 0, frame, unit, location);
}

static U32 __fastcall TurretCount(EEGraphicObject *) { return sIsWithoutPoint ? 0 : sTest->Random(0, 1); }

static S32 __fastcall TurretOf(EEGraphicObject *, int, GEModel *model, U32 &index)
{
    sTest->Put(model == (GEModel *)sModels[1]);
    if (sTest->OneIn(3))
        return 3;
    index = sTest->Random(0, 1);
    return 0;
}

DIFFTEST(HighWallBetween, "FUN_00637f5a")
{
    bool (*isBetween)(EEComplexUnit *, EEUnit *, EEUnit **, S32 *, S32 *);
    S32 i;

    t.Function(isBetween);
    sTest = &t;
    sUnitTable.Copy("EEComplexUnit::vftable", 60);
    Replace(t, "FUN_0063379d", (void *)TilesBetween);
    Replace(t, "FUN_00637c09", (void *)IsWallHigher);
    Replace(t, "ModelPoint_004d4d8e::FUN_004d4ec4", (void *)PointOfUnit);
    Replace(t, "ModelPoint_004d4d8e::FUN_004d4f4b", (void *)PointOfTurret);
    Replace(t, "EEGraphicObject::FUN_0040dd91", (void *)TurretCount);
    Replace(t, "EEGraphicObject::FUN_004d2979", (void *)TurretOf);
    sPoints = new ModelPoints_00570597;
    for (i = 0; i < 2; i++) {
        sPoint[i] = (ModelPoint_004d4d8e *)new U32[2];
        sPoint[i]->mModel = sModels[i];
        sPoints->mPoints.push_back(sPoint[i]);
        sModels[i]->mBoundingBoxes = sBoxes[i];
    }
    while (t.Case(20000)) {
        EEUnit *between = NULL;
        S32 x = 77;
        S32 y = 78;

        MakeWorld(t);
        for (i = 0; i < 2; i++) {
            EEComplexUnit *thing = sThings[i];
            GETransformation &location = const_cast<GETransformation &>(thing->GetLocation());

            for (S32 j = 0; j < 2; j++)
                sBoxes[i][j] = GEBoundingBox(GE3DPoint(-1.0f, -1.0f, 0.0f),
                                             GE3DPoint(t.RandomFloat(0.1f, 2.0f), t.RandomFloat(0.1f, 2.0f), t.RandomFloat(0.1f, 3.0f)));
            sGraphics[i].Clear();
            for (S32 k = 0; k < 2; k++) {
                sGraphics[i]->mModels[k] = sModels[t.Random(0, 1)];
                sGraphics[i]->mWeaponMounts[k] = sPoints;
            }
            sUnitTable.Give(thing);
            sUpgrades[i]->mGraphic = sGraphics[i];
            sUpgrades[i]->mField_e8 = t.RandomFloat(0.3f, 1.2f);
            sUpgrades[i]->mHitPoints = t.Random(5, 9);
            sClasses[i]->mField_3b0 = t.OneIn(3);
            sClasses[i]->mIsInSet86 = t.OneIn(8);
            location.MakeIdentity();
            location.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), 0.0f, 0.0f);
            thing->mTileX = t.Random(0, 8);
            thing->mTileY = t.Random(0, 8);
            location.SetPosition(thing->mTileX + 0.5f, thing->mTileY + 0.5f, t.RandomFloat(0.0f, 3.0f));
            thing->mModel.SetScale(t.RandomFloat(0.5f, 2.0f));
            thing->mModel.mFrame = t.Random(0, 1);
            thing->mAnimation = t.Random(0, 1);
            thing->mUnknown2e8 = t.Random(0, 1);
            thing->mUnknown204 = sTurretAngles[i];
            thing->mUnknown204[0] = t.RandomFloat(-3.0f, 3.0f);
            thing->mUnknown204[1] = t.RandomFloat(-3.0f, 3.0f);
            thing->mHitPoints = t.OneIn(8) ? 0 : t.Random(1, 9);
        }
        sThings[0]->mComplexUnit = sThings[0];
        sIsWithoutPoint = t.OneIn(4);
        if (sIsWithoutPoint) {
            if (t.OneIn(2))
                sThings[0]->mUnknown2e8 = 2;
            else
                sGraphics[0]->mWeaponMounts[0] = sGraphics[0]->mWeaponMounts[1] = NULL;
        }
        t.Put(isBetween(sThings[0], sThings[1], &between, &x, &y));
        t.Put(x);
        t.Put(y);
        PutThing(t, between);
    }
}
