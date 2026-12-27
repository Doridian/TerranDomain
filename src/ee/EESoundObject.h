// EESoundObject: a sound of db\dbsounds.dat, which the sound engine has while
// something references it.
#ifndef EE_EESOUNDOBJECT_H
#define EE_EESOUNDOBJECT_H

#include "../common/StaticAssert.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EEDatabase.h"

#include <vector>

class FSFileSpec;

class EESoundObject {
public:
    EESoundObject();
    virtual ~EESoundObject();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static void FUN_004d4947(FSFileSpec &file);     // writes which are loaded
    static EESoundObject *FUN_00405a58(U32 index)
    {
        return index < DAT_008d1f78.size() ? DAT_008d1f78[index] : NULL;
    }

    float GetField_7c() const { return mField_7c; }
    U32 GetSound() const { return mSound; }
    void FUN_004aef7f(float volume);                // sets mField_7c
    S32 FUN_004d49a6();                             // references it: the first loads it
    void FUN_004d4a51();                            // plays it once
    S32 FUN_004d4a69(float, float, float);
    bool IsLooping() const { return mField_78; }

    void FUN_004d4aee();                            // drops a reference: the last unloads it

public:
    UString mFile;
    float mField_7c;                                // a hundredth of the table's
    U32 mSound;                                     // the sound engine's number for it
    U32 mField_6c;
    U32 mField_70;
    S32 mField_74;
    U32 mReferenceCount;
    bool mField_78;
    volatile bool mIsLoading;                       // another thread is at it

    static std::vector<EESoundObject *> DAT_008d1f78;
    static Class_004cfb95 DAT_008d1f70;
};

ASSERT_SIZE(EESoundObject, 0x30);

class EEGraphicObject;
class EEPlayer;
class GE3DPoint;
class SESMInstanceNode;

// plays it if the player is the one who plays here
// how loud a sound at a place is for the camera, and where; the last one is for nothing
void FUN_0062ecd1(float volume, const GE3DPoint &location, float *loudness, float *pan, float *pitch, float reach);

U32 FUN_0053bb1d(EEPlayer *player, EESoundObject *sound);

// the sound of a graphic at a place, if the frame that has just come (isNew) is one that begins a sound of its
// animation: starts it, in place of the one that plays. Without a new frame it only follows the place. Gives the
// sound that plays then, with a reference more
SESMInstanceNode *FUN_0053bfa4(const GE3DPoint &location, EEGraphicObject *graphic, U32 animation, SESMInstanceNode *sound,
                               U32 frame, bool isNew);

// loads a sound from a file, and starts it; both -1 without. The name may have .wav or .mp3 at its end, or neither
void FUN_00534d85(const UString &name, U32 flags, U32 *sample, U32 *instance, bool isOneShot);

extern UWideString DAT_00913ab8;                // the folder of the campaign that is played, before the names of its sounds

#endif
