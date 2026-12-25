// The places a formation gives its units, for each kind of it. The units are
// only their classes' size.
#include "TableFile.h"

#define private public
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEFormation.h"
#include "../../src/ee/EEUnitClass.h"

const S32 kMost = 24;

template <class T>
class Made {
public:
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }

private:
    U32 mBytes[(sizeof(T) + 3) / 4];
};

static void Place(Test &t, EEFormationKind first, EEFormationKind last)
{
    static Made<EEComplexUnit> sUnits[kMost];
    static Made<EEUnitClass> sClasses[kMost];
    EEFormation *(*make)(EEFormationKind);

    t.Find("EEFormation::FUN_004d7cfc", make);
    while (t.Case(3000)) {
        std::vector<EEComplexUnit *> units;
        std::vector<EEFormationSlot> slots;
        S32 count = t.OneIn(6) ? t.Random(0, 1) : t.Random(2, kMost);
        EEFormation *formation = make((EEFormationKind)t.Random(first, last));
        S32 i;

        for (i = 0; i < count; i++) {
            sClasses[i]->mOuterCollisionSphere = t.OneIn(8) ? 0.0f : t.RandomFloat(0.1f, 3.0f);
            sUnits[i]->mClass = sClasses[i];
            units.push_back(sUnits[i]);
        }
        formation->mOrientation.SetOrientationYPR(t.RandomFloat(0.0f, 6.0f), 0.0f, 0.0f);
        formation->mLocation = GE3DPoint(t.RandomFloat(0.0f, 100.0f), t.RandomFloat(0.0f, 100.0f), t.RandomFloat(-1.0f, 1.0f));
        formation->mFacing = t.RandomFloat(0.0f, 6.0f);
        for (S32 times = 0; times < 2; times++) {       // a wedge changes its own vectors and back
            formation->FUN_004d7235(units, slots);
            t.Put((U32)slots.size());
            for (i = 0; i < (S32)slots.size(); i++) {
                t.Put(slots[i].mLocation.GetX());
                t.Put(slots[i].mLocation.GetY());
                t.Put(slots[i].mLocation.GetZ());
                t.Put(slots[i].mFacing);
                for (S32 j = 0; j < count; j++)
                    if (slots[i].mUnit == sUnits[j])
                        t.Put(j);
            }
        }
        formation->Dereference();
    }
}

DIFFTEST(FormationLine, "EEFLine::FUN_004d7235")
{
    Place(t, kFormationShortLine, kFormationStaggeredLine);
}

DIFFTEST(FormationLineOffsets, "EEFLine::EEFLine")
{
    Place(t, kFormationShortLine, kFormationStaggeredLine);
}

DIFFTEST(FormationWedge, "EEFWedge::FUN_004d7235")
{
    Place(t, kFormationDeepWedge, kFormationShallowWedge);
}

DIFFTEST(FormationCircle, "EEFCircle::FUN_004d7235")
{
    Place(t, kFormationInwardCircle, kFormationOutwardCircle);
}
