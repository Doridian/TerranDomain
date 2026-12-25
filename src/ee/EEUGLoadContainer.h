// EEUGLoadContainer: what the orders to get into a unit or a building have in
// common. The units and what they get into all have one. "Units\EEUGLoadContainer.cpp".
#ifndef EE_EEUGLOADCONTAINER_H
#define EE_EEUGLOADCONTAINER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/U2DPoint.h"
#include "EEUnitGoal.h"
#include "UReferenceContainer.h"

class EEComplexUnit;
class EEUnit;

class EEUGLoadContainer : public EEUnitGoal {
public:
    EEUGLoadContainer(unsigned char kind, EEComplexUnit *container,
                      const UReferenceContainer<EEComplexUnit *> &units, const U2DPoint<S32> &containerTile,
                      const U2DPoint<S32> &unitTile, float distance, bool unknown1c);
    EEUGLoadContainer(unsigned char kind, EEComplexUnit *container, std::vector<EEComplexUnit *> &units,
                      bool unknown1c);
    EEUGLoadContainer(unsigned char kind, bool unknown1c);
    virtual ~EEUGLoadContainer();
    virtual void FUN_00614060(EEComplexUnit *unit);
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text) = 0;
    virtual void FUN_0060aaa1(UWideString &text);
    virtual bool Slot24() { return true; }
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_006285bf();
    virtual S32 FUN_004c2099() { return kStatePrepareToMove; }
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file) = 0;
    virtual void FUN_0060cace(EEComplexUnit *unit);
    virtual S32 FUN_0060b3ee(U32 major, U32 minor);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file) = 0;
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by);
    virtual bool FUN_004c209f(EEComplexUnit *unit) { return true; }
    virtual S32 FUN_006147d9() = 0;                                 // how much is in the container
    virtual S32 FUN_006147e3() = 0;                                 // how much can be
    virtual bool FUN_00614a1f(EEComplexUnit *unit) = 0;
    virtual S32 FUN_006143ca() = 0;
    virtual S32 FUN_006143d7() = 0;
    virtual void FUN_00613982(std::vector<EEComplexUnit *>::iterator where);    // one less
    virtual bool FUN_00614484(EEComplexUnit *unit) = 0;             // it gets in
    virtual void FUN_0061416e() = 0;                                // mMinimumLoadingDistanceSquared
    virtual void FUN_006141b6() = 0;                                // where they meet

    void FUN_0061321d(EEComplexUnit *unit);                         // one more
    void FUN_00613252(const UReferenceContainer<EEComplexUnit *> &units);
    void FUN_00613277(std::vector<EEComplexUnit *> &units);
    void FUN_0061329c();
    void FUN_00613419();                                            // none any more
    bool FUN_00613666(EEComplexUnit *unit);                         // whether it's near enough to get in
    S32 FUN_0061382c(U32 major, U32 minor, FSFile &file, const UString &id);
    void FUN_00613a4c(EEComplexUnit *unit);                         // one less
    S32 FUN_00613a5c(U32 major, U32 minor, FSFile &file, const UString &id);
    bool FUN_00613cf3(EEComplexUnit *unit);                         // whether it's one of them
    bool HasUnit(EEComplexUnit *unit) { return mLoadableUnits.Contains(unit); } // the same

    UReferenceContainer<EEComplexUnit *> mLoadableUnits;    // 20  "Loadable Unit List"
    std::vector<U32> mUnknown34;                            // 34  their ids while loading
    GE3DPoint mActualDestination;                           // 44  "Actual Destination"
    EEComplexUnit *mContainer;                              // 50  "Container Unit ID"; its id while loading
    U2DPoint<S32> mContainerRendezvousTile;                 // 54  "Container Rendevous Tile"
    U2DPoint<S32> mLoadableUnitRendezvousTile;              // 5c  "Loadable Unit Rendevous Tile"
    float mMinimumLoadingDistanceSquared;                   // 64  "Minimum Loading Distance Squared"
};

ASSERT_SIZE(EEUGLoadContainer, 0x68);

#endif
