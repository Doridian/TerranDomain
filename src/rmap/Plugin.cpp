// What the plug-in exports: docs/ENGINE.md, the plug-ins, and
// src/common/RandomMap.h. All take the map and return 0 when all is well.
#include "../common/Platform.h"
#include "Areas.h"
#include "HeightMap.h"
#include "Positions.h"
#include "Resources.h"
#include "Script.h"
#include "Shallows.h"

#define PLUGIN_API extern "C" __declspec(dllexport)

static S32 gType = 'rmap';
static UString gName("Default");

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }

PLUGIN_API UString &PIMGetName() { return gName; }

PLUGIN_API S32 PIMGetType() { return gType; }

PLUGIN_API bool PIMIsValid() { return true; }

PLUGIN_API S32 EERMPIMCreateFlatMap(RandomMap &map) { return FUN_1000115e(map); }

PLUGIN_API S32 EERMPIMCreateHeightMap(RandomMap &map) { return FUN_1000a301(map); }

PLUGIN_API S32 EERMPIMCreateNeutralLandWaterMap(RandomMap &) { return 0; }

PLUGIN_API S32 EERMPIMCreatePlayerLandWaterMap(RandomMap &map) { return FUN_1000149a(map, FUN_10006fd5, true, true); }

PLUGIN_API S32 EERMPIMCreateTrees(RandomMap &map) { return FUN_10001b86(map); }

PLUGIN_API S32 EERMPIMFilterHeightMap(RandomMap &map) { return FUN_1000a38a(map); }

PLUGIN_API S32 EERMPIMGenerateNeutralPositions(RandomMap &map) { return FUN_10002173(map, (float)(U32)map.riverWidth); }

PLUGIN_API S32 EERMPIMGeneratePlayerPositions(RandomMap &map) { return FUN_10002438(map); }

PLUGIN_API S32 EERMPIMGenerateResources(RandomMap &map) { return FUN_10002bc6(map); }

PLUGIN_API S32 EERMPIMGenerateShallows(RandomMap &map) { return FUN_10002c87(map); }

PLUGIN_API S32 EERMPIMSetRandomMapValues(RandomMap &map, const UString &name) { return FUN_1000c268(map, name); }
