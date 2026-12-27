// EEGroup: some units of a player, with a formation. The kinds: what the player
// has selected, what it has saved under a number, and what an order was given to.
#ifndef EE_EEGROUP_H
#define EE_EEGROUP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"
#include "Passable.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UString.h"

#include <map>
#include <vector>

class EEComplexUnit;
class EEFormation;
class EEGroupPathRequest;
class EEPlayer;
class FSFile;
class GERectangle;

// Units that one search for a way does for (FUN_005f70a3).
struct EEGroupPart {
    enum Kind {
        kNone,
        kPassable,                      // they can enter the same tiles
        kSubmarines,                    // in one area
        kFliers                         // in one area
    };

    EEGroupPart() { mArea = 0; mKind = kNone; }

    EEComplexUnit *GetUnit(S32 index) const { return mUnits[index]; }

    std::vector<EEComplexUnit *> mUnits;
    Passable_0061e60c mPassable;        // 10
    U2DRectangle<S32> mTiles;              // 28  where they are
    short mArea;                        // 38  of the path finding, for the last two kinds
    Kind mKind;                         // 3c
};

ASSERT_SIZE(EEGroupPart, 0x40);

class EEGroup : public UReferenceCounter {
public:
    EEGroup(EEPlayer *player);
    virtual ~EEGroup();
    virtual void FUN_005f62fd(EEComplexUnit *unit);             // adds one
    virtual void FUN_005f6409(S32 request);                     // gives up a search
    virtual bool FUN_005f6507(EEComplexUnit *unit) const;             // whether the unit is in it
    virtual bool FUN_005f6615(EEComplexUnit *unit);             // whether it waits for a way
    virtual EEComplexUnit *FUN_0055d81b(U32 index) const { return mUnits[index]; }
    virtual U32 FUN_0055d82a() const { return mUnits.size(); }
    virtual S32 FUN_005f667d(U32 major, U32 minor, FSFile &file);   // loads it: ids in place of units
    virtual void FUN_005f6dca();                                // collects mUnknown38
    virtual void FUN_005f6dfc();                                // empties it
    virtual void FUN_005f6e9e(EEComplexUnit *unit);             // takes one out
    virtual S32 FUN_005f6f62(U32 major, U32 minor);             // after loading everything: ids to units
    virtual S32 FUN_005f6fea(U32 major, U32 minor, FSFile &file) const;   // saves it
    virtual void FUN_005f912f() = 0;                            // takes out who doesn't belong in it any more
    virtual void FUN_005f6809(EEGroupPathRequest *request);     // a way was found: each unit gets its own
    virtual void FUN_005f7699();                                // looks which searches are done

    EEGroup &operator=(const EEGroup &other);

    void FUN_005f6377(GERectangle &rectangle);                  // where its units are
    Passable_0061e60c FUN_005f6454() const;                           // what all of them can enter
    void FUN_005f652a(EEGroup *other);                          // takes over another's units and formation
    EEComplexUnit *FUN_005f658e(S32 classType) const;                 // the first of a class type, or NULL
    EEComplexUnit *FUN_005f65b7(U32 flags) const;                     // the first with one of mUnknown4dc's flags
    S32 FUN_005f65eb(S32 classType) const;                            // how many of a class type
    EEGroupPathRequest *FUN_005f6627(EEComplexUnit *unit);      // the search that a unit waits for
    void FUN_005f670a(const U2DPoint<S32> &from, const U2DPoint<S32> &to, EEGroupPart &part);
    void FUN_005f670a(const U2DPoint<S32> &from, const U2DPoint<S32> &to, const EEGroupPart &part); // asks for a way
    void FUN_005f6e52(S32 request);                             // the same as FUN_005f6409
    void FUN_005f6ec9(S32 index);                               // takes one out
    void FUN_005f707b(EEFormation *formation);                  // mFormation
    EEComplexUnit *FUN_004039d7() const { return FUN_0055d82a() != 0 ? FUN_0055d81b(0) : NULL; }

    // divides units by what they can enter and, if isNear, by how far apart they are
    static void FUN_005f70a3(std::vector<EEComplexUnit *> &units, std::vector<EEGroupPart *> &parts, S32 distance,
                             bool isNear);

    // how many it has of a unit class (dbobjects.index)
    U32 FUN_00404ac4(U32 unitClass)
    {
        std::map<U32, U32>::iterator count = mCounts.find(unitClass);
        return count != mCounts.end() ? (*count).second : 0;
    }

    bool FUN_004dd705(U32 unitClass) { return mCounts.find(unitClass) != mCounts.end(); }       // whether it has one

    std::map<S32, EEGroupPathRequest *> mRequests;              // 8   the searches it waits for, by their ids
    std::map<U32, U32> mCounts;                                 // 14  how many it has of a unit class
    std::vector<EEComplexUnit *> mUnits;                        // 20
    EEPlayer *mPlayer;                                          // 30
    EEFormation *mFormation;                                    // 34
    U32 mUnknown38;                                             // 38  all its classes' mUnknown4dc

    // names of what is saved, used by none
    static UString DAT_00941478;
    static UString DAT_00941460;
};

ASSERT_SIZE(EEGroup, 0x3c);

#endif
