// Class_0053db01: loads a saved game's or a scenario's file into an EEGameState (the
// class's name isn't known).
#ifndef EE_CLASS_0053DB01_H
#define EE_CLASS_0053DB01_H

#include "../common/Types.h"

#include <vector>

class EEGameState;
class EEPPlayerHelper;
class FSFile;
class FSPersistent;
class UString;

class Class_0053db01 {
public:
    Class_0053db01(EEGameState *state);

    bool FUN_0053dee3(FSFile &file);                            // opens the file, too: whether it worked

private:
    S32 FUN_0053db9c(const std::vector<S32> &chunks, FSFile *file);     // the parts
    bool FUN_0053dfe7(FSFile *file, FSFile *chunks);            // all of it: both are the same file
    S32 FUN_0053e25d(FSFile *file, FSPersistent *&persistent);  // the next part
    S32 FUN_0053e2a3(EEPPlayerHelper *helper);                  // takes the players over

    EEGameState *mState;                                        // 0
};

bool FUN_0053db0c(const UString &file);                         // whether it's a scenario's name, by its end
bool FUN_0053db96();                                            // whether it's a scenario that is loaded just now
// loads only the part with this tag
S32 FUN_0053e117(const UString &file, S32 tag, FSPersistent *&persistent);

#endif
