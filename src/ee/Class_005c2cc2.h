// Class_005c2cc2: a line of chat or of the game's messages, as it's posted to the
// interface and kept in the list of the last ones (the class's name isn't known).
#ifndef EE_CLASS_005C2CC2_H
#define EE_CLASS_005C2CC2_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEColor.h"
#include "../lle/UWideString.h"

class FSFile;

class Class_005c2cc2 {
public:
    Class_005c2cc2();                           // 005c2cc2

    GEColor mColor;                             // 0  of the name
    UWideString mName;                          // c  who says it
    UWideString mText;                          // 20
    U32 mKind;                                  // 34 1 is a scenario's, 2 isn't kept
    U32 mTime;                                  // 38 how long it's shown
};

ASSERT_SIZE(Class_005c2cc2, 0x3c);

void FUN_005c2b74(const Class_005c2cc2 *line);  // keeps a copy: the last 40
S32 FUN_005c2c10(U32 major, U32 minor, FSFile &file);   // loads them from a saved game
S32 FUN_005c2ce9(U32 major, U32 minor, FSFile &file);   // saves them

#endif
