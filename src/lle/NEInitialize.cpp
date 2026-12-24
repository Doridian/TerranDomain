// The start and the end of the network engine. Its file's name isn't known:
// lle has no string of it.
#include "ErrorSystem.h"
#include "NEProtocol.h"
#include "PIMModule.h"
#include "UShutdown.h"

void NEShutdown(bool);

S32 NEInitialize(FSFileSpec &directory)
{
    PIMModule *module;
    S32 result = URegisterShutdown(NEShutdown);
    if (result == keseOK) {
        result = PIMModule::GetFirstModule(directory, kPluginNetwork, module);
        while (result == keseOK) {
            NEProtocol *protocol = new NEProtocol(module);
            if (!module->IsValid())
                delete protocol;
            result = PIMModule::GetNextModule(module);
        }
        if (result == kErrorNoMoreFiles)
            result = NEProtocol::GetCount() > 0 ? keseOK : kErrorNotFound;
    }
    return result;
}

void NEShutdown(bool)
{
    while (NEProtocol::GetCount() > 0) {
        NEProtocol *protocol = NULL;
        NEProtocol::GetProtocol(0, protocol);
        delete protocol;
    }
}
