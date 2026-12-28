// A hash of the game's state after a tick, to compare two builds of it (docs/REPLAY.md, docs/PORT.md).
// The hook DLL compiles it with VC6 (hook/ee/statehash.cpp), and the port will with its own
// compiler: it takes the fields of src/'s classes by their names, never an address, a size or an
// offset, so the same state gives the same numbers in both.
#ifndef PORT_STATEHASH_H
#define PORT_STATEHASH_H

#include "../src/common/Types.h"

// What a tick's line has, after the tick's own number: a hash of each part.
struct StateLine {
    U32 mRandom;        // the generator's seed
    U32 mClock;
    U32 mUnits;         // the sum of the units' hashes
    U32 mOrder;         // their ids as the tick goes through them
    U32 mPlayers;
    U32 mWorld;         // the game's own checksum, from every 32nd tick
    U32 mUnitCount;
};

typedef void (*StateWriter)(const char *text, U32 size);

// The hashes after the tick (from 1). With a writer all fields go there, too, a line an object:
// the tick, the kind and number of the object, and name=value (hexadecimal) for each. Of what
// isn't hashed on every tick only what this one has, unless the whole state is asked for.
void HashState(U32 tick, StateLine &line, StateWriter writer, bool isWhole);

#endif
