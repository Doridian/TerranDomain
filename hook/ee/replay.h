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

// The settings of a network game that goes on from a file: a saved game (kind 2) or a scenario (1), for so many people,
// P1 to PN, as the lobby has them once all is agreed on. False: there is no such file, or it
// isn't for them.
bool set_places(unsigned kind, const char *name, unsigned people);

// From now on the older lobby's way: who joins gets an open place, and the host's file. people: the host's; else 0.
void open_places(unsigned people);

#endif
