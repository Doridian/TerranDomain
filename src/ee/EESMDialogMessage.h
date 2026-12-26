// EESMDialogMessage: something a scenario has said to the player: the text, who says it and
// for how long. The user interface shows them one after the other.
#ifndef EE_EESMDIALOGMESSAGE_H
#define EE_EESMDIALOGMESSAGE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

class FSFile;

class EESMDialogMessage {
public:
    EESMDialogMessage();
    EESMDialogMessage(const EESMDialogMessage &other);
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);

    EESMDialogMessage &operator=(const EESMDialogMessage &other);

    UWideString mText;                          // 4
    UWideString mSound;                         // 18
    S32 mCameraTime;                            // 2c
    U32 mUnknown30;                             // 30
    U32 mUnknown34;                             // 34
    U32 mUnit;                                  // 38 the ID of who says it
    bool mIsCinematic;                          // 3c
};

ASSERT_SIZE(EESMDialogMessage, 0x40);

#endif
