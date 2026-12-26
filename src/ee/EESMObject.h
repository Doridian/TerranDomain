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

class EEUnit;
class FSFile;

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

    U32 GetUnit(U32 place) const { return mUnits[place]; }          // an ID (our name)
    void FUN_005b8f23(const UWideString &name);                     // its name, and those of conditions about it
    bool FUN_005b5cae(bool);                                        // whether there are as many units as it wants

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

#endif
