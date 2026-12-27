// EEPPlayerHelper: the players, as a saved game has them (from RTTI).
#ifndef EE_EEPPLAYERHELPER_H
#define EE_EEPPLAYERHELPER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"
#include "../lle/UString.h"

#include <vector>

class EEGameState;
class EEPlayer;
class EEWorld;

class EEPPlayerHelper : public FSPersistent {
public:
    EEPPlayerHelper();                                          // for loading
    EEPPlayerHelper(const EEWorld &world);                      // for saving

    virtual void GetChecksum(ESChecksum &checksum) const;
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual FSPersistent *CreateDefault() const;

    // 13 if there's nothing loaded
    S32 FUN_0053ef87(U32 &localPlayer);
    S32 FUN_0053efa4(std::vector<EEPlayer *> &players);
    void FUN_006048ab(EEGameState &state);                      // nothing

private:
    static EEPlayer *FUN_0053f10d(S32 kind);                    // a new one
    static S32 FUN_0053f16d(EEPlayer *player);                  // what kind he is

public:
    std::vector<EEPlayer *> mPlayers;                           // 8
    U32 mLocalPlayerIndex;                                      // 18 the original's name (a checksum's)
    U32 mCount;                                                 // 1c 3; EEWorld::mUnknownb8c, those above are the scenario's?
    bool mIsForLoading;                                         // 20
    bool mIsLoaded;                                             // 21

    // the names of what is saved
    static UString DAT_00919990;
    static UString DAT_00919978;
    static UString DAT_00919968;
    static UString DAT_00919958;
};

ASSERT_SIZE(EEPPlayerHelper, 0x24);

#endif
