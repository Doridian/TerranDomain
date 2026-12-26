// EEPathManagerNode: a search that the path manager goes on with each tick.
// docs/PATHFINDING.md.
#ifndef EE_EEPATHMANAGERNODE_H
#define EE_EEPATHMANAGERNODE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEAIAStarGraphMachineBase;
class EEAIAStarMachineBase;
class EEAutoPathRequest;
class EEComplexUnit;

class EEPathManagerNode {
public:
    EEPathManagerNode(EEComplexUnit *unit = NULL, EEAIAStarMachineBase *machine = NULL,
                      EEAIAStarGraphMachineBase *graphMachine = NULL, EEAutoPathRequest *request = NULL)
        : mMachine(machine), mGraphMachine(graphMachine), mUnknown20(0), mUnknown28(0), mUnknown24(0), mUnknown2c(0), mTurns(0)
    {
        mRequest = NULL;
        mUnit = NULL;
        FUN_004a09b4(unit);
        FUN_004a09ce(request);
    }
    virtual ~EEPathManagerNode()
    {
        FUN_004a099f();
        FUN_004a0989();
    }

    const U2DPoint<S32> &GetGoal() const { return mGoal; }      // (all our names)
    void SetGoal(const U2DPoint<S32> &goal) { mGoal = goal; }
    EEAIAStarMachineBase *GetMachine() const { return mMachine; }
    EEAIAStarGraphMachineBase *GetGraphMachine() const { return mGraphMachine; }
    EEAutoPathRequest *GetRequest() const { return mRequest; }
    EEComplexUnit *GetUnit() const { return mUnit; }
    S32 GetTurns() const { return mTurns; }

    void FUN_004a0989();                                // lets go of the request
    void FUN_004a099f();                                // and of the unit
    void FUN_004a09b4(EEComplexUnit *unit);
    void FUN_004a09ce(EEAutoPathRequest *request);
    void FUN_004a665c()                                 // for another search
    {
        FUN_004a099f();
        FUN_004a0989();
        mUnknown20 = 0;
        mUnknown28 = 0;
        mMachine = NULL;
        mGraphMachine = NULL;
        mUnknown24 = 0;
        mUnknown2c = 0;
        mTurns = 0;
        mGoal.SetXY(0, 0);
    }

    unsigned char mUnknown4[4];                         // never set
    U2DPoint<S32> mGoal;                                // 8   where to
    EEAIAStarMachineBase *mMachine;                     // 10  over tiles,
    EEAIAStarGraphMachineBase *mGraphMachine;           // 14  or over the graph
    EEAutoPathRequest *mRequest;                        // 18  for a group, or NULL
    EEComplexUnit *mUnit;                               // 1c  or NULL
    S32 mUnknown20;                                     // 20  0, and not used, as the next three
    S32 mUnknown24;                                     // 24
    S32 mUnknown28;                                     // 28
    S32 mUnknown2c;                                     // 2c
    S32 mTurns;                                         // 30  how many it has had
    unsigned char mUnknown34[4];                        // never set
};

ASSERT_SIZE(EEPathManagerNode, 0x38);

#endif
