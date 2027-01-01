// Random maps of ours: planets with land and seas on them, in space (docs/RANDOMMAP.md, "Planets with seas"). They need The
// Art of Conquest's space.
#ifndef PORT_PLANETS_H
#define PORT_PLANETS_H

struct RandomMap;

// Where the planets are, and who starts where on them; after the positions are made
void PlanetsLay(RandomMap &map);

// The tiles of land that an area gets
float PlanetsGetLand(const RandomMap &map, unsigned area);

// The land along each planet's edge: no sea is beside space
void PlanetsAddRims(RandomMap &map);

// Our scripts: the name without an extension, and the text, or NULL
struct PlanetsScript {
    const char *mName;
    const char *mText;
};
extern const PlanetsScript kPlanetsScripts[];
extern const unsigned kPlanetsScriptCount;
const char *PlanetsFindScript(const char *name);

#endif
