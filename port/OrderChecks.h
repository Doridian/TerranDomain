// What arrives over the network is checked before the game does it (docs/NETWORK.md, "What a port has to check"): the
// original believes all of it. Both are behind kFixOrdersAreChecked (src/common/Fixes.def).
#ifndef TD_ORDERCHECKS_H
#define TD_ORDERCHECKS_H

#include "../src/common/Types.h"

class EEMessage;
class NEMessage;

// For the host: whether a player who isn't the host may send this at all, and names himself where it names a player.
// `slot` is his connection's.
bool IsMessageAllowed(const NEMessage &message, unsigned char slot);

// For every copy, just before a message is executed: whether what it names is there and the sender's. It depends on the
// state of the simulation alone, and changes nothing, so that all copies leave out the same ones.
bool IsOrderAllowed(const EEMessage &order);

// What an amount of a resource costs who gives it: with the tribute's tax
S32 TributeCost(S32 amount, float tax);
// The most that can be given of what there is, and no more than was asked for
S32 PayableTribute(S32 amount, S32 available, float tax);

#endif
