// EECPMilitaryAidPackage: the defence of one town, a computer player's own or
// an ally's: how badly it needs it, and the groups that do it. The name is its
// RTTI's; docs/COMPUTERPLAYER.md.
#ifndef EE_EECPMILITARYAIDPACKAGE_H
#define EE_EECPMILITARYAIDPACKAGE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEComputerPlayer;
class EEPlayer;
class EETown;
class FSFile;

// (our name) enemies near a town: where they'd get into it first
struct EECPThreat {
    EECPThreat() : mTile(0, 0), mUnknown8(0), mEnemy(0), mPlayer(0), mAttack(0), mDefense(0) {}
    EECPThreat(const EECPThreat &other)
    {
        mTile = other.mTile;
        mUnknown8 = other.mUnknown8;
        mEnemy = other.mEnemy;
        mPlayer = other.mPlayer;
        mAttack = other.mAttack;
        mDefense = other.mDefense;
    }
    EECPThreat &operator=(const EECPThreat &other)
    {
        mTile = other.mTile;
        mUnknown8 = other.mUnknown8;
        mEnemy = other.mEnemy;
        mPlayer = other.mPlayer;
        mAttack = other.mAttack;
        mDefense = other.mDefense;
        return *this;
    }

    U2DPoint<S32> mTile;                // 0    the tile of the town's hull that's nearest to them
    S32 mUnknown8;                      // 8    0
    U32 mEnemy;                         // c    the player who threatens the town most
    U32 mPlayer;                        // 10   whose the town is
    S32 mAttack;                        // 14   how strong they are, the farther the more (sic)
    S32 mDefense;                       // 18   and the town's own soldiers there

    bool operator==(const U2DPoint<S32> &tile) const { return mTile == tile; }
};

ASSERT_SIZE(EECPThreat, 0x1c);

// EECPMilitaryAidPackage::mState (our names)
enum {
    kAidAtEase = 0,                     // the town is safe
    kAidDefends = 1,
    kAidUnknown2 = 2,                   // nothing sets these two but a saved game
    kAidUnknown3 = 3
};

class EECPMilitaryAidPackage {
public:
    EECPMilitaryAidPackage(EEComputerPlayer *player);
    virtual ~EECPMilitaryAidPackage() { FUN_00481248(); }
    EECPMilitaryAidPackage &operator=(const EECPMilitaryAidPackage &other);     // all but the tile

    void FUN_0048098a();                            // asks for more groups if it needs them, and deals them out
    void FUN_00480b4e();                            // these set its state,
    U2DPoint<S32> FUN_00480b56();                   // mTile from the town as it is
    void FUN_00480bcc();                            // its groups aren't needed now
    void FUN_00480c4d(S32 state);                   // another state
    U32 FUN_00480c7f(U32 time);                     // its update: ms until the next
    S32 FUN_00480d08(U32 major, U32 minor, FSFile &file);       // loads it
    void FUN_00480eff(const std::vector<EECPThreat> &threats);  // sends each group to where one of them is
    void FUN_00481186();                            // forgets the groups that are no more
    S32 FUN_00481200(U32 major, U32 minor);         // after loading everything
    void FUN_00481248();                            // lets its groups go
    S32 FUN_004812a5(U32 major, U32 minor, FSFile &file);       // saves it
    void FUN_004813a6();
    U32 FUN_004813ae(EETown *town);                 // the updates of each state
    U32 FUN_0048143e(EETown *town);
    U32 FUN_0048149d(EETown *town);
    U32 FUN_004814f3(EETown *town);
    bool FUN_0047a606() const;                      // whether it's of no use: the town is safe, or nobody is there

    // these four (our names)
    S32 GetTown() const { return mTown; }
    U32 GetGroup(S32 index) const { return mGroups[index]; }
    std::vector<U32>::const_iterator GetGroupsBegin() const { return mGroups.begin(); }
    std::vector<U32>::const_iterator GetGroupsEnd() const { return mGroups.end(); }
    U32 FUN_0040dd91() const { return mGroups.size(); }

    // our names
    std::vector<U32> mGroups;           // 4    the numbers of its groups
    U2DPoint<S32> mTile;                // 14   the middle of the town; one of its tiles in a saved game
    EEComputerPlayer *mComputer;        // 1c   who does it
    EEPlayer *mPlayer;                  // 20   whose the town is
    float mNeed;                        // 24   EECPDefenseCommander::FUN_004759ce of the town
    S32 mTown;                          // 28   its number
    S32 mState;                         // 2c   kAidDefends and so on
    U32 mNextUpdate;                    // 30
    U32 mNextGroup;                     // 34   when it may ask for a group again
    U32 mEnemy;                         // 38   who threatens it most
};

ASSERT_SIZE(EECPMilitaryAidPackage, 0x3c);

#endif
