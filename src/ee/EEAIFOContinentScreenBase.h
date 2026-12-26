// EEAIFOContinentScreenBase: which continents are worth a look (the class's name is
// from RTTI). The function objects that EEAIContinentManager asks derive from it.
#ifndef EE_EEAIFOCONTINENTSCREENBASE_H
#define EE_EEAIFOCONTINENTSCREENBASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEAIContinent;

class EEAIFOContinentScreenBase {
public:
    virtual ~EEAIFOContinentScreenBase() {}
    virtual bool FUN_00459082(const EEAIContinent *continent) { return continent != NULL; }
    virtual bool FUN_00459075(U16 number) { return number != 0; }       // by its number
};

ASSERT_SIZE(EEAIFOContinentScreenBase, 4);

#endif
