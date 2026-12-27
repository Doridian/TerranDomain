#include "EERandomMap.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GE3DPoint.h"
#include "../lle/PIMModule.h"
#include "EEGameOptions.h"
#include "RandomMapFiles.h"

#define EE_FILE "C:\\sssi development\\Empire Earth\\Random Map\\EERandomMap.cpp"

const U32 kMaxTries = 10;               // (these are our names)
const S32 kLargestSeed = 2000000;

std::vector<EERandomMapGenerator> EERandomMap::sRandomMapGenerators;
FSFileSpec EERandomMap::DAT_00943538;

S32 FUN_0066d402(const EEGameOptions &options, const std::vector<EEPlayer *> &players, U32 ownPlace,
                 const UWideString &script, U32 seed, EEMap *map, GE3DPoint &location)
{
    PIMModule *module;
    U32 tries = 0;
    U32 theGeneratorIndex;
    S32 width;
    S32 height;
    S32 result;

    options.FUN_00524e1f(width, height);
    for (U32 i = 0; theGeneratorIndex = i, i < EERandomMap::sRandomMapGenerators.size(); i++)
        if (EERandomMap::sRandomMapGenerators[i].mFile.EqualsIgnoreCase(script))
            break;
    if (!(theGeneratorIndex < EERandomMap::sRandomMapGenerators.size()))
        ESVerify(EE_FILE, 0x4d3, "theGeneratorIndex < EERandomMap::sRandomMapGenerators.size()");
    result = PIMModule::GetFirstModule(EERandomMap::DAT_00943538, kPluginRandomMap, module);
    while (result == keseOK) {
        EERandomMapGenerator &generator = EERandomMap::sRandomMapGenerators[i];
        if (generator.mPlugin.EqualsIgnoreCase(module->GetName())) {
            bool isValid;
            do {
                EERandomMap *randomMap = new EERandomMap(module, options, players);
                randomMap->CreateRandomMap(ownPlace, theGeneratorIndex, seed, map, location);
                isValid = FUN_0066b631(randomMap->mMap, map);
                seed = randomMap->mMap.randomIntegers.Generate(0, kLargestSeed);
                tries++;
                delete randomMap;
            } while (!isValid && tries <= kMaxTries);
            ESDebugOut("!Playable random map created after %d attempts.\n", tries);
            module->Unload();
            break;
        }
        result = PIMModule::GetNextModule(module);
    }
    return result;
}

U32 FUN_0066d5bc()
{
    return EERandomMap::sRandomMapGenerators.size();
}

const UWideString &FUN_0066d5d7(U32 index)
{
    return EERandomMap::sRandomMapGenerators[index].mName;
}

const UWideString &FUN_0066d5e9(const UWideString &file)
{
    for (U32 i = 0; i < EERandomMap::sRandomMapGenerators.size(); i++)
        if (file == EERandomMap::sRandomMapGenerators[i].mFile)
            break;
    if (i < EERandomMap::sRandomMapGenerators.size())
        return EERandomMap::sRandomMapGenerators[i].mName;
    return file;
}

const UWideString &FUN_0066d650(U32 index)
{
    return EERandomMap::sRandomMapGenerators[index].mFile;
}

S32 FUN_0066d65e(const UWideString &name, S32 &index)
{
    S32 result = kErrorNotFound;
    for (U32 i = 0; i < EERandomMap::sRandomMapGenerators.size(); i++)
        if (name == EERandomMap::sRandomMapGenerators[i].mFile) {
            result = keseOK;
            index = i;
            break;
        }
    return result;
}
