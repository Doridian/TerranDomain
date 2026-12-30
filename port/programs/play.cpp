// The game without a picture, sound or player, to compare what it computes with the original (docs/REPLAY.md):
//   play GAME OWN RECORDING HASHES TICKS [FIRST LAST DUMP]
// GAME is the game's directory, which is only read, and OWN another, on top of it, with settings.txt (the registry's
// values) and what the game writes.
#include <stdio.h>
#include <stdlib.h>
#include <string>

#include <windows.h>

#include "../RandomMaps.h"
#include "../Replay.h"
#include "../platform/Modules.h"
#include "../platform/Registry.h"
#include "../render/Rasterizer.h"
#include "../silent/Plugins.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR commandLine, int);

int main(int count, char **arguments)
{
    if (count != 6 && count != 9) {
        fprintf(stderr, "play GAME OWN RECORDING HASHES TICKS [FIRST LAST DUMP]\n");
        return 2;
    }
    std::string own = arguments[2];
    ReplayArguments replay = { arguments[3], arguments[4], (U32)atoi(arguments[5]), 0, 0, NULL };
    if (count == 9) {
        replay.mFirstDumped = atoi(arguments[6]);
        replay.mLastDumped = atoi(arguments[7]);
        replay.mDump = arguments[8];
    }
    PlatformMount('C', own, true);
    PlatformMount('C', arguments[1], false);
    PlatformOpenRegistry(own + "/settings.txt");
    RenderRegister();
    RandomMapsRegister();
    SilentRegisterSound();
    SilentRegisterNetwork();
    if (!ReplayOpen(replay))
        return 2;
    char none[1] = { 0 };
    WinMain(NULL, NULL, none, 0);
    fprintf(stderr, "play: the game ended before the recording\n");
    return 1;
}
