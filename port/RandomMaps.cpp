#include "RandomMaps.h"

#include "../src/common/RandomMap.h"
#include "../src/lle/UString.h"
#include "platform/Modules.h"

// src/rmap/Plugin.cpp's
extern "C" {
UString &PIMGetName();
U32 PIMGetType();
bool PIMIsValid();
S32 EERMPIMSetRandomMapValues(RandomMap &map, const UString &name);
#define STEPS(DO) \
    DO(GeneratePlayerPositions) DO(GenerateNeutralPositions) DO(CreatePlayerLandWaterMap) DO(CreateNeutralLandWaterMap) \
    DO(CreateFlatMap) DO(CreateHeightMap) DO(GenerateShallows) DO(FilterHeightMap) DO(GenerateResources) DO(CreateTrees)
#define DECLARE(name) S32 EERMPIM##name(RandomMap &map);
STEPS(DECLARE)
}

static FARPROC Find(const char *name)
{
    static const struct {
        const char *mName;
        FARPROC mFunction;
    } kFunctions[] = {
        { "PIMGetName", (FARPROC)PIMGetName }, { "PIMGetType", (FARPROC)PIMGetType }, { "PIMIsValid", (FARPROC)PIMIsValid },
        { "EERMPIMSetRandomMapValues", (FARPROC)EERMPIMSetRandomMapValues },
#define ENTRY(name) { "EERMPIM" #name, (FARPROC)EERMPIM##name },
        STEPS(ENTRY)
    };
    for (const auto &function : kFunctions)
        if (strcmp(function.mName, name) == 0)
            return function.mFunction;
    return NULL;
}

void RandomMapsRegister() { PlatformAddPlugin("Default.dll", Find); }
