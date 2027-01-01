// Whether a bug of the original is fixed. Only in the port: `#ifdef PORT`, and in it `if (IsFixed(kFix...))`.
#ifndef EE_COMMON_FIXES_H
#define EE_COMMON_FIXES_H

#ifdef PORT
#include <string>

enum Fix {
#define FIX(name, kind, where) kFix##name,
#include "Fixes.def"
#undef FIX
    kFixCount
};

extern bool gIsFixed[];
inline bool IsFixed(Fix fix) { return gIsFixed[fix]; }

// Before a game starts: "all", "none", or names with + and - before them after one of these or without, with commas
// between ("none,+UnitsGoneAreLeftOut"). False if it has a name that there isn't, which is then in `unknown`
bool SetFixes(const char *which, const char **unknown);

// What is added to the game's version, so that only those whose games go on alike play together: the number below, and a hash
// of the fixes in force that change the simulation. The number goes up with a change of the simulation that isn't a fix
enum { kSimulationVersion = 10 };
std::string GetSimulationMark();

void ListFixes(void (*tell)(const char *name, const char *kind, const char *where));
#endif

#endif
