#include "../../src/common/Edition.h"

#include "Platform.h"

bool gIsConquest;
S32 kEpochCount = 14;
S32 kUnitClassCount = 768;
S32 kClassTypeCount = 30;
U32 kGraphicSetCount = 70;
U32 kNumFamilies = 57;
U32 kSaveVersion = 231;
S32 kAirTrafficKinds = 2;

void EditionSetConquest(const char *baseGame)
{
    gIsConquest = true;
    kEpochCount = 15;
    kUnitClassCount = 871;
    kClassTypeCount = 35;
    kGraphicSetCount = 72;
    kNumFamilies = 60;
    kSaveVersion = 250;
    kAirTrafficKinds = 4;
    PlatformMount('D', baseGame, false);
}
