#include "EESEEQuickLoad.h"

EESEEQuickLoad::EESEEQuickLoad(EESEAQuickSaveLoad &action)
    : mAction(action)
{
    mAction.Reference();
}
