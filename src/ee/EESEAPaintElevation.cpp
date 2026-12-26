#include "EESEAPaintElevation.h"

#include "../lle/GETerrainMesh.h"
#include "../lle/UIRadioButton.h"
#include "EEEffectManager.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEUIFSEPaint.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// How steep the ground gets: the height of a step, and the steps of the two kinds of brush, with what
// the editor's page has for them (these are our names)
#define SMOOTH_STEP 0.20412414f
#define SMOOTH_SLOPE 0.40824828f
#define STEEP_STEP 0.81649655f
#define STEEP_SLOPE 1.6329931f

enum {
    kButtonSmooth = 0x96,
    kButtonSteep = 0x97,
    kControlPaint = 0xa1
};

EESEAPaintElevation::EESEAPaintElevation(signed char height) : mHeight(height)
{
}

EESEAPaintElevation::~EESEAPaintElevation()
{
}

void EESEAPaintElevation::FUN_0040164c()
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEElevationBox box;
    float z;
    float limit;
    float slope;
    float part;
    bool isSet;

    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    if (((UIRadioButton *)gUIManager->GetScenarioEditor()->GetControlById(kButtonSmooth))->GetIsChecked() == true) {
        z = mHeight * SMOOTH_STEP;
        isSet = true;
        slope = SMOOTH_SLOPE;
        limit = 0.0f;
        part = 1.0f;
    } else if (((UIRadioButton *)gUIManager->GetScenarioEditor()->GetControlById(kButtonSteep))->GetIsChecked() == true) {
        z = mHeight * STEEP_STEP;
        isSet = true;
        slope = STEEP_SLOPE;
        limit = 0.0f;
        if (z < STEEP_SLOPE)
            part = 0.4f;
        else
            part = 0.26f;
    } else {
        isSet = false;
        z = 0.0f;
        limit = SMOOTH_SLOPE;
        slope = STEEP_SLOPE;
        part = 1.0f;
    }
    while (!mBoxes.empty()) {
        box = mBoxes.back();
        mBoxes.pop_back();
        mDone.push_back(box);
        map->FUN_00518cb8(box.mLeft, box.mRight, box.mTop, box.mBottom, z, limit, slope, part, isSet);
        map->FUN_0051357b(box.mLeft, box.mRight + 1, box.mBottom, box.mTop + 1);
        map->FUN_00512fb0(box.mLeft - 2, box.mRight + 3, box.mBottom - 2, box.mTop + 3);
        DAT_009428a8->FUN_00515ac4(box.mLeft, box.mRight, box.mTop, box.mBottom);
    }
    ((EEUIFSEPaint *)gUIManager->GetScenarioEditor()->GetControlById(kControlPaint))->FUN_00593d9d();
    EEWorld::DAT_00918300.mEffects->FUN_004fc9c7(box.mLeft, box.mTop, box.mRight, box.mBottom);
    DAT_009428a8->FUN_00515611();
}

bool EESEAPaintElevation::FUN_00598362(S32 left, S32 top, S32 right, S32 bottom)
{
    EEElevationBox box;
    bool isChanged = false;
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    for (S32 y = top + 1; y >= bottom; y--)
        for (S32 x = left; x <= right + 1; x++)
            if (mesh.GetIsValidPoint(x, y) && mesh.GetZ(x, y) != mHeight)
                isChanged = true;
    if (isChanged) {
        box.mLeft = left;
        box.mTop = top;
        box.mRight = right;
        box.mBottom = bottom;
        mBoxes.push_back(box);
    }
    return isChanged;
}
