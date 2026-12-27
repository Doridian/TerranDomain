// EEUnitClass::mField_224, the kinds of unit that counter each other
// (mField_228 to 230 are the ones that it counters). Those that the computer
// player's code tells apart; names only where the classes in them say it (ours).
#ifndef EE_UNITFAMILIES_H
#define EE_UNITFAMILIES_H

enum {
    kFamily1 = 1,
    kFamily3 = 3,                       // siege weapons
    kFamily10 = 10,
    kFamily13 = 13,                     // against what flies
    kFamily15 = 15,                     // aircraft carriers
    kFamily16 = 16,
    kFamily20 = 20,
    kFamily21 = 21,                     // ships
    kFamilyHero = 27,
    kFamily28 = 28,
    kFamily30 = 30
};

#endif
