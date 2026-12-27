// The circle that a part of a computer player's group stands in: which units
// are in it, in which order, and how wide it is.
#include "ComputerWorld.h"

#include "../../src/ee/EECPAttackFormation.h"

static Made<EECPAttackSubGroupUnit> sSoldiers[kThings];

DIFFTEST(ComputerCircle, "EECPAttackFormation::FUN_0045257a")
{
    EECPAttackFormationNode *(EECPAttackFormation::*make)(UnitsByClass &, EECPAttackFormationNode *, U32, S32,
                                                          EEFormationKind, S32, float, bool, bool);
    static Made<EECPAttackFormation> sFormation;
    static Made<EECPAttackFormationNode> sBefore;

    t.Function(make);
    sTest = &t;
    sFormation.Clear();
    while (t.Case(20000)) {
        EECPAttackFormation *formation = sFormation;
        UnitsByClass units;
        S32 i;

        MakeWorld(t);
        for (i = 0; i < kThings; i++) {
            sSoldiers[i].Clear();
            sSoldiers[i]->mUnit = sThings[i];
            sUpgrades[i]->mRange = (float)t.Random(0, 2);
            sClasses[i]->mOuterCollisionSphere = t.OneIn(3) ? 0.0f : t.Random(1, 900) * 0.01f;
        }
        for (i = t.Random(0, kThings); i > 0; i--)
            units.insert(UnitsByClass::value_type(t.Random(0, 3), (EECPAttackSubGroupUnit *)sSoldiers[i - 1]));

        EECPAttackFormationNode *before = t.OneIn(3) ? NULL : (EECPAttackFormationNode *)sBefore;
        EECPAttackFormationNode *node = (formation->*make)(units, before, t.Random(0, 15), t.Random(-1, 2),
                                                           (EEFormationKind)t.Random(0, 5), t.Random(0, 9),
                                                           t.Random(0, 90) * 0.1f, t.OneIn(2), t.OneIn(2));

        t.Put((U32)formation->mNodes.size());
        t.Put(node != NULL);
        for (U32 n = 0; n < formation->mNodes.size(); n++) {
            EECPAttackFormationNode *made = formation->mNodes[n];

            Tell(made == node, made->mBefore == before, made->mKind);
            Tell(made->mUnknown60, made->mFlags, made->mIndex);
            t.Put(made->mUnknown6c);
            t.Put(made->mRadius);
            t.Put((U32)made->mUnits.size());
            for (U32 u = 0; u < made->mUnits.size(); u++)
                t.Put((S32)((Made<EECPAttackSubGroupUnit> *)made->mUnits[u] - sSoldiers));
            delete made;
        }
        formation->mNodes.clear();
    }
}
