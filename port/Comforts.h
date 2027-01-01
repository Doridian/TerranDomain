// What a player of later strategy games expects of the interface: bars for the hit points of units that aren't selected, how
// many work and how many don't, keys for all who are idle, and one rally point for several buildings. Only the interface's:
// what changes the game goes out as the original's orders, so others in a network game needn't have it. All of it is off
// without Look::mHasComforts.
#ifndef TD_COMFORTS_H
#define TD_COMFORTS_H

#include "../src/common/Types.h"
#include "../src/lle/GE2DPoint.h"
#include "../src/lle/UIEvent.h"

class EEUnit;
class UIForm;

// whose hit points show without the mouse over them; the selected ones' always do
enum { kBarsOfSelected, kBarsOfHurt, kBarsOfAll, kBarsCount };

bool ComfortsShowBar(EEUnit &unit);

// The numbers on the pictures of the resources and of the population: who gathers it, and who is idle
void ComfortsAddNumbers(UIForm *form);              // before the form is opened the first time
void ComfortsShowNumbers(UIForm *form);

// Sends the rally point of `first` to the other selected buildings, too
void ComfortsSetRallyOfOthers(EEUnit &first, const GE2DPoint &point, U32 targetID, bool isQueued);

// Selects all of the player's own units of a class, wherever they are
void ComfortsSelectClass(U32 unitClass);

// all citizens, or all others that can move, who have nothing to do
class ComfortSelectIdle : public UIEvent {
public:
    ComfortSelectIdle(bool isCitizen) : mIsCitizen(isCitizen) {}
    virtual ~ComfortSelectIdle() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    bool mIsCitizen;
};

// the next of kBarsOf...; the settings keep it
class ComfortNextBars : public UIEvent {
public:
    virtual ~ComfortNextBars() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

#endif
