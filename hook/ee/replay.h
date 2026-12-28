// What the replay harness's files share (docs/REPLAY.md).
#ifndef HOOK_EE_REPLAY_H
#define HOOK_EE_REPLAY_H

#include <windows.h>

const unsigned ORDER_SIZE = 0x100;

struct RandomOrder {                // an order's bytes, as they go over the wire
    unsigned size;
    unsigned char bytes[ORDER_SIZE];
};

// Orders at random for the player at this machine, out of the world as it is: a selection and what
// its first unit may do, mostly. The same for the same seed, player and world.
// without: a flag for each type of message that isn't to be sent.
// isLate: the orders come some ticks later, when units may be gone. How many it made.
unsigned random_orders(unsigned seed, const bool *without, bool isLate, RandomOrder *out, unsigned room);

#endif
