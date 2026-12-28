// EETeam: players that are allied for good, with what they win by.
#ifndef EE_EETEAM_H
#define EE_EETEAM_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"

#include <algorithm>
#include <vector>

class EEPlayer;
class EETeam;
class FSFile;

class EEVictoryCondition {
public:
    virtual ~EEVictoryCondition() {}
    virtual U32 FUN_0052c5cf() = 0;             // whether the team has won: 1
};

class EEVCWonder : public EEVictoryCondition {
public:
    EEVCWonder(EETeam *team) : mUnknown4(0), mTeam(team) {}
    virtual U32 FUN_0052c5cf();
    virtual S32 FUN_0052c559(U32 major, U32 minor, FSFile *file);       // loads it

    bool FUN_0052c3a0();                        // whether the team has enough wonders together
    // the player whose wonder is the last of those it needs, or NULL, and how long it has to stand yet
    EEPlayer *FUN_0052c3f9(U32 &time);

    U32 mUnknown4;
    EETeam *mTeam;
};

ASSERT_SIZE(EEVCWonder, 0xc);

class EETeam : public FSRestorable {
public:
    EETeam() { mVictoryCondition = new EEVCWonder(this); }
    EETeam(U32 player, U32 other)
    {
        FUN_0052bca0(player);
        FUN_0052bca0(other);
        mVictoryCondition = new EEVCWonder(this);
    }
    explicit EETeam(const std::vector<U32> &players)
    {
        mPlayers = players;
        mVictoryCondition = new EEVCWonder(this);
    }
    EETeam(const EETeam &other)
    {
        mPlayers = other.mPlayers;
        mVictoryCondition = new EEVCWonder(this);
    }
    ~EETeam() { delete mVictoryCondition; }
    EETeam &operator=(const EETeam &other)
    {
        FSRestorable::operator=(other);
        mPlayers = other.mPlayers;
        return *this;
    }
    virtual void GetChecksum(ESChecksum &checksum) const;
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);

    void FUN_0052bc6c(const EETeam &other);                     // its players, too
    void FUN_0052bca0(U32 player);                              // adds one, if it isn't in it
    void FUN_0052bcfb(U32 player, std::vector<U32> &others);    // the players without one
    bool FUN_0052bd63(U32 player, U32 other) const;             // whether both are in it
    U32 FUN_0052be5d();                                         // whether it has won: 1

    U32 GetPlayer(U32 index) const { return mPlayers[index]; }        // (our name)
    U32 FUN_0040dd91() const { return mPlayers.size(); }
    U32 GetPlayerCount() const { return mPlayers.size(); }      // (our name)
    bool FUN_004413d0(U32 player) const
    {
        return std::find(mPlayers.begin(), mPlayers.end(), player) != mPlayers.end();
    }

    std::vector<U32> mPlayers;                                  // 4
    EEVCWonder *mVictoryCondition;                              // 14
};

ASSERT_SIZE(EETeam, 0x18);

#endif
