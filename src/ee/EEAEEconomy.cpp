#include "EEAEEconomy.h"

#include "../lle/UFloat.h"

bool EEAEEconomy::FUN_0066354c(S32 kind, S32 before, S32 *value)
{
    bool result = false;

    if (kind == kAreaValueEconomy) {
        *value = URound(before * EE_MAX(0.0f, EE_MIN(10.0f, FUN_00664160())));
        result = true;
    }
    return result;
}
