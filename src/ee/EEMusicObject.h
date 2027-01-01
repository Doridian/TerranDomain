// EEMusicObject: a piece of music, db\dbmusic.dat, and for which of 14 moods
// it can be played.
#ifndef EE_EEMUSICOBJECT_H
#define EE_EEMUSICOBJECT_H

#include "../common/StaticAssert.h"
#include "../lle/UReferenceCounter.h"
#include "../lle/URandom.h"
#include "../lle/UWideString.h"
#include "EEDatabase.h"

#include <vector>

class FSFileSpec;
struct DbMusicRow;

#ifdef PORT
const U32 kMusicKindCount = 15;                 // with the epoch of The Art of Conquest
#else
const U32 kMusicKindCount = 14;
#endif

class EEMusicObject : public UReferenceCounter {
public:
    EEMusicObject(DbMusicRow &row);
    virtual ~EEMusicObject();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static EEMusicObject *FUN_004d42fa(U32 kind);   // the next of its kind, in an order drawn anew each time round

    S32 FUN_004d4435();                             // references the score: the first loads it
    S32 FUN_004d44f9();                             // drops a reference

    // (the getters' names are ours)
    S32 GetScore() const { return mScore; }
    KEPT GetInGain() const { return mField_a0; }
    KEPT GetHighFrequencyRatio() const { return mField_a4; }
    KEPT GetMix() const { return mField_a8; }
    KEPT GetTime() const { return mField_ac; }

private:
    static S32 FUN_004d3e81(DbMusicRow &row);       // a row from Data\Music\New Music.txt instead of the table

    UWideString mFile;
    S32 mScore;                                     // -1 while not loaded
    float mField_a0;
    float mField_a4;
    float mField_a8;
    float mField_ac;
    U32 mScoreReferenceCount;
    bool mKinds[kMusicKindCount];
    volatile bool mIsLoading;                       // another thread is at it

    static std::vector<EEMusicObject *> DAT_008d1e78[kMusicKindCount];
    static std::vector<EEMusicObject *> DAT_008d1d90[kMusicKindCount];     // those still to come this time round
    static URandomIntegers DAT_008d1d80;
};

ASSERT_SIZE(EEMusicObject, 0x44);

#endif
