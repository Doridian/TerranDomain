// EESMObject: what a scenario's conditions and effects call an object: a list of units, or a
// description that finds them anew each time. (From RTTI. The names of fields are tools/scn.py's,
// from what the code does with them.)
#ifndef EE_EESMOBJECT_H
#define EE_EESMOBJECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <map>
#include <vector>

class EEPlayer;
class EEUnit;
class EEUnitClassUpgrade;
class FSFile;
class GE2DPoint;

class EESMObject {
public:
    EESMObject();
    virtual ~EESMObject();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual void FUN_005b7dfc(std::map<U32, U32> &places);    // areas have moved in their list
    virtual void FUN_005b7d69(U32 area, U32 other);                 // two changed places, or one is gone (-1)
    virtual void FUN_005b7e0e(std::map<U32, U32> &places);    // the same for objects
    virtual void FUN_005b7d9f(U32 object, U32 other);
    virtual void FUN_005b7e32(U32 unit, U32 other);                 // another in the place of a unit
    virtual S32 Save(U32 major, U32 minor, FSFile *file);

    // our names
    U32 GetPlayers() const { return mPlayers; }
    U32 GetType() const { return mType; }
    U32 GetDbObject() const { return mDbObject; }
    U32 GetCountFrom() const { return mCountFrom; }
    U32 GetCountTo() const { return mCountTo; }
    U32 GetArea() const { return mArea; }
    U32 GetNearObject() const { return mNearObject; }
    U32 GetAmongObject() const { return mAmongObject; }
    U32 GetInArea() const { return mInArea; }
    U32 GetIsNear() const { return mIsNear; }
    U32 GetInRange() const { return mInRange; }
    U32 GetUnknown74() const { return mUnknown74; }
    U32 GetUnknown78() const { return mUnknown78; }
    U32 GetUnknown7c() const { return mUnknown7c; }
    bool GetUnknown80() const { return mUnknown80; }
    bool GetUnknown81() const { return mUnknown81; }
    U32 GetUnit(U32 place) const { return mUnits[place]; }          // an ID (our name)
    void FUN_005b8f23(const UWideString &name);                     // its name, and those of conditions about it
    bool FUN_005b58a3(U32 unitClass);                               // whether units of a class can be meant
    // whether a unit is near one of its: that sees it (0), can reach it (1) or is next to it (2)
    bool FUN_005b599a(EEUnit *unit, U32 distance, bool isOther);    // isOther: the unit sees or reaches one of its
    bool FUN_005b5af3(S32 x, S32 y, U32 distance, bool findsAnew);  // the same for a tile
    void FUN_005b5bdc(const EESMObject *other);                     // copies it
    bool FUN_005b5cae(bool evenIfDead);                             // finds its units: whether there are as many as it wants
    S32 FUN_005b636a();                                             // a class of unit that it means, -1 without
    // a place for a new unit of a class, where the object says
    bool FUN_005b65a5(U32 unitClass, GE2DPoint &place, bool triesOutside);
    S32 FUN_005b6fa0(U32 property, bool isInPercent, EEUnit *unit, S32, S32);   // a property of a unit
    void FUN_005b7b02(std::vector<U32> &units);                     // gets mUnits
    void FUN_005b8fb2(U32 object);                                  // mAmongObject, unless it goes round in a circle
    void FUN_005b90a3(const std::vector<U32> &units);               // sets mUnits

    UWideString mName;                          // 4
    std::vector<U32> mUnits;                    // 18 IDs
    U32 mPlayers;                               // 28
    U32 mType;                                  // 2c
    U32 mDbObject;                              // 30
    U32 mCountFrom;                             // 34
    U32 mCountTo;                               // 38
    U32 mArea;                                  // 3c
    U32 mDistance;                              // 40
    U32 mNearObject;                            // 44
    U32 mAmongObject;                           // 48
    U32 mProperty;                              // 4c
    U32 mRangeFrom;                             // 50
    U32 mRangeTo;                               // 54
    U32 mUnknown58;                             // 58
    U32 mUnknown5c;                             // 5c
    U32 mUnknown60;                             // 60
    U32 mID;                                    // 64
    U32 mInArea;                                // 68
    U32 mIsNear;                                // 6c
    U32 mInRange;                               // 70
    U32 mUnknown74;                             // 74
    U32 mUnknown78;                             // 78
    U32 mUnknown7c;                             // 7c
    bool mUnknown80;                            // 80
    bool mUnknown81;                            // 81
    bool mInPercent;                            // 82
};

ASSERT_SIZE(EESMObject, 0x84);

// changes a property of a unit (EESMObject::FUN_005b6fa0) by a random number from a range, or from outside
// of it: how is 0 add, 1 take away, 2 set
void FUN_005b8823(U32 property, bool isInPercent, EEUnit *unit, S32 from, U32 to, bool isOutside, U32 how);
// changes a property of a player's class, as an upgrade does; how as above, but 2 takes away, too
void FUN_005b80ff(U32 property, bool isInPercent, EEPlayer *player, EEUnitClassUpgrade *upgrade, U32 number, U32 how);

#endif
