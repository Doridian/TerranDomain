#include "ModelPoints.h"

#include "../lle/GEModel.h"

void ModelPoints_00570597::FUN_004d4d49()
{
    for (U32 i = 0; i < mPoints.size(); i++) {
        ModelPoint_004d4d8e *point = mPoints[i];
        if (point != NULL) {
            point->mModel->Dereference();
            delete point;
        }
        mPoints[i] = NULL;
    }
    mPoints.clear();
}
