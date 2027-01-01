// The economy of a computer player that has the rules of people (EEComputerPlayer::PlaysFair): what it is to buy next, who
// gathers what for it, and what has to wait. The original's goes by what it has asked for so far, which is only good enough
// when everything costs 1 % (docs/COMPUTERPLAYER.md, "Fair"). Everybody's computer reckons the same: only whole numbers
// and the simulation's state.
#ifndef TD_FAIRCOMPUTER_H
#define TD_FAIRCOMPUTER_H

#include "../src/common/Types.h"

class EECPCivilizationManager;
class EEComputerPlayer;
class EETechTreeNode;

// Every tick, in place of EECPResourceManager::FUN_0048d263's choices
void FairGather(EECPCivilizationManager &civilization, U32 time);

// Whether it may buy one of these now, if it can pay for it: what comes first has its share put by
bool FairMayBuy(EEComputerPlayer &player, EETechTreeNode &node);

// How many citizens it wants
S32 FairCitizens(EEComputerPlayer &player);

// Whether the next epoch's turn has come
bool FairMayAdvance(EECPCivilizationManager &civilization);

// Whether its army is large enough for an attack, for what it knows of its enemies
bool FairMayAttack(EEComputerPlayer &player);

#endif
