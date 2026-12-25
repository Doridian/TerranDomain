#include "EEGroupPathRequest.h"

#include "EEAutoPathRequest.h"
#include "EEPathManager.h"

EEGroupPathRequest::EEGroupPathRequest(EEAutoPathRequest *request, const std::vector<S32> &units, U32 unknown30)
    : mRequest(NULL)
{
    if (request != NULL)
        request->Reference();
    mRequest = request;
    mUnits = units;
    mUnknown30 = unknown30;
}

EEGroupPathRequest::~EEGroupPathRequest()
{
    if (mRequest != NULL)
        mRequest->Dereference();
}

void EEGroupPathRequest::FUN_005f6180()
{
    if (mRequest != NULL) {
        DAT_00917d00.FUN_004a351e(mRequest);
        mRequest->Dereference();
        mRequest = NULL;
    }
}
