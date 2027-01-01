// Makes random maps with src/rmap from the tests' settings and scripts (tests/rmap/Print.h), for tools/port.py to
// compare with the original's:
//
//   maps DIRECTORY SEEDS FIRST       DIRECTORY has scripts/, names.txt and keywords.rmv (tools/rmap_test.py)
#include "../platform/Platform.h"
#include <stdlib.h>

#include "../../src/common/Fixes.h"
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/FileSystem.h"

#include "../../tests/rmap/Print.h"

extern "C" {
S32 EERMPIMSetRandomMapValues(RandomMap &map, const UString &name);
S32 EERMPIMGeneratePlayerPositions(RandomMap &map);
S32 EERMPIMGenerateNeutralPositions(RandomMap &map);
S32 EERMPIMCreatePlayerLandWaterMap(RandomMap &map);
S32 EERMPIMCreateNeutralLandWaterMap(RandomMap &map);
S32 EERMPIMCreateFlatMap(RandomMap &map);
S32 EERMPIMCreateHeightMap(RandomMap &map);
S32 EERMPIMGenerateShallows(RandomMap &map);
S32 EERMPIMFilterHeightMap(RandomMap &map);
S32 EERMPIMGenerateResources(RandomMap &map);
S32 EERMPIMCreateTrees(RandomMap &map);
}

int main(int count, char **arguments)
{
    // in the order of kSteps
    static const Step kOurs[] = {
        EERMPIMGeneratePlayerPositions, EERMPIMGenerateNeutralPositions, EERMPIMCreatePlayerLandWaterMap,
        EERMPIMCreateNeutralLandWaterMap, EERMPIMCreateFlatMap, EERMPIMCreateHeightMap, EERMPIMGenerateShallows,
        EERMPIMFilterHeightMap, EERMPIMGenerateResources, EERMPIMCreateTrees,
    };
    if (count != 4) {
        fprintf(stderr, "maps DIRECTORY SEEDS FIRST\n");
        return 2;
    }
    const char *fixes = getenv("TD_FIX"), *unknown;         // else none: as the original
    if (!SetFixes(fixes != NULL ? fixes : "none", &unknown)) {
        fprintf(stderr, "maps: TD_FIX: no fix %s\n", unknown);
        return 2;
    }
    PlatformMount('C', arguments[1], false);
    ESInitialize(NULL);
    FSInitialize("");
    PrintMaps(atoi(arguments[2]), atoi(arguments[3]), EERMPIMSetRandomMapValues, kOurs);
    return 0;
}
