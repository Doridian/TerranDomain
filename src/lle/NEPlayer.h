// NEPlayer: a player as the network engine sees one (lle's exports). ee's
// server keeps them.
#ifndef LLE_NEPLAYER_H
#define LLE_NEPLAYER_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "UWideString.h"

class LLE_API NEPlayer {
public:
    NEPlayer(UWideString *name, unsigned char sendToSlot, U32 applicationStartTime)
        : mSendToSlot(sendToSlot)
    {
        mName = new UWideString(*name);
        mReadyToPlay = false;
        mApplicationStartTime = applicationStartTime;
    }
    ~NEPlayer() { delete mName; }

    U32 GetApplicationStartTime() const { return mApplicationStartTime; }
    UWideString *GetPlayerName() { return mName; }
    bool GetReadyToPlay() const { return mReadyToPlay; }
    unsigned char GetSendToSlot() { return mSendToSlot; }
    void SetReadyToPlay(bool isReady) { mReadyToPlay = isReady; }

private:
    UWideString *mName;
    unsigned char mSendToSlot;          // the message manager's and the connection's
    bool mReadyToPlay;
    U32 mApplicationStartTime;
};
ASSERT_SIZE(NEPlayer, 0xc);

#endif
