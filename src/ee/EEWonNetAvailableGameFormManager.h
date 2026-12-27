// EEWonNetAvailableGameFormManager: when the form of the lobby's games is to be filled anew (from RTTI).
#ifndef EE_EEWONNETAVAILABLEGAMEFORMMANAGER_H
#define EE_EEWONNETAVAILABLEGAMEFORMMANAGER_H

#include "../common/StaticAssert.h"
#include "../lle/TMTimer.h"
#include "../lle/UIFormManager.h"

class EEWonNetAvailableGameFormManager : public UIFormManager {
public:
    EEWonNetAvailableGameFormManager();         // 00662e72
    virtual ~EEWonNetAvailableGameFormManager();        // 00662ebf

    static EEWonNetAvailableGameFormManager *FUN_00662edf();    // the form's, made when it's first needed

    TMPoll *GetTimer() const { return mTimer; }

private:
    TMPoll *mTimer;                             // 4  every three seconds (this and GetTimer: our names)
};

ASSERT_SIZE(EEWonNetAvailableGameFormManager, 8);

#endif
