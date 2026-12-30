// What the original Default.dll makes of the tests' maps (Print.h), for the port to be compared with:
//   print SEEDS FIRST
// Built and run by tools/rmap_test.py.
#include "Print.h"

int main(int argc, char **argv)
{
    HMODULE original = LoadLibrary("Default.dll");
    Step steps[sizeof kSteps / sizeof kSteps[0]];
    if (argc < 3 || original == 0) {
        printf(argc < 3 ? "print SEEDS FIRST\n" : "Default.dll doesn't load\n");
        return 2;
    }
    for (U32 i = 0; i < sizeof steps / sizeof steps[0]; i++) {
        steps[i] = (Step)GetProcAddress(original, kSteps[i]);
        if (steps[i] == 0) {
            printf("no %s\n", kSteps[i]);
            return 2;
        }
    }
    PrintMaps(atoi(argv[1]), atoi(argv[2]), (ReadScript)GetProcAddress(original, "EERMPIMSetRandomMapValues"), steps);
    return 0;
}
