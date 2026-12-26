#include "EESEACreateBlankMap.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/GETransformation.h"
#include "../lle/TSLocks.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "EEAIContinentManager.h"
#include "EEGraphics.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEScenarioManager.h"
#include "EESEAPaintTerrain.h"
#include "EETerrainTable.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "EEUIMiniMap.h"

#include <stdio.h>

#define EE_FILE "C:\\sssi development\\Empire Earth\\Scenario Editor Actions\\EESEACreateBlankMap.cpp"
#define SQRT_2 1.4142135f

// the controls of the page for a new map, and the ground below water (our names)
enum {
    kMapElevationMap = 0x75,
    kMapGreatestHeight = 0x78,                  // the greatest number of the elevation map
    kMapHeight = 0x79,                          // and how high that is
    kMapDepth = 0x7c,
    kMapGreatestDepth = 0x7d,
    kTerrainShallows = 0x1f
};

EESEACreateBlankMap::EESEACreateBlankMap(U32 width, U32 height, U32 terrain)
    : mWidth(width), mHeight(height)
{
    mTerrain = terrain;
    gUserInterfaceThread->FUN_0066192f(this);
}

void EESEACreateBlankMap::FUN_0040164c()
{
    gGraphicsThread->FUN_005103fe();
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    gUIManager->UnlockUIForCopyData();
    while (!gGraphicsThread->IsPaused())
        Sleep(1);
    gUIManager->LockUIForCopyData();
    EEWorld::DAT_00918300.mLock->WriteLock();
    EEWorld::DAT_00918300.FUN_0053b90b();
    EEWorld::DAT_00918300.FUN_005334dc(new EEScenarioManager);
    EEWorld::DAT_00918300.FUN_00531191(new EEEnvironmentManager);
    FUN_005957f7();
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    DAT_00917bc8.FUN_00426a47(map);
    if (EETerrainTable::FUN_004d5d21(mTerrain)->mField_a4 > 0) {
        EESEAPaint *paint = new EESEAPaintTerrain(mTerrain, EETerrainTable::FUN_004d5d21(mTerrain)->mField_88);
        paint->FUN_00598362(0, map->GetSize() - 1, map->GetSize() - 1, 0);
        gUserInterfaceThread->FUN_0066192f(paint);
        paint->Dereference();
    }
    EEWorld &world = EEWorld::DAT_00918300;
    DAT_00917bc8.FUN_00427d42(world.GetMap());
    world.FUN_0052f26a(map);
    float middle = map->GetSize() * 0.5f;
    EEWorld::DAT_00918300.mCamera.FUN_0051ec85(GE3DPoint(middle, middle, 0.0f), true, true);
    DAT_009428a8->FUN_00514536(EEWorld::DAT_00918300.GetMap());
    EEUIMiniMap::FUN_0065ec44(DAT_009428a8);
    DAT_009428a8->FUN_00515a8e();
    DAT_009428a8->FUN_005150f2();
    DAT_009428a8->FUN_00515611();
    gGraphicsThread->FUN_004ffd92();
    gGraphicsThread->FUN_004ffd4f();
    gGraphicsThread->FUN_005104e3();
}

// Two files make an elevation map: NAME.txt with its width and height, NAME.dat with a signed 16-bit
// number for each of its points, row by row (docs/FORMATS.md). It's laid over the map's diamond.
void EESEACreateBlankMap::FUN_005957f7()
{
    GETransformation toElevations;
    FSFileSpec elevationFile;
    FSFileSpec sizeFile;
    char line[32];
    U32 columns = 0;
    U32 rows = 0;
    U32 playerCount = EEWorld::DAT_00918300.mPlayerCount;
    short *elevations = NULL;
    S32 height = 0;
    S32 greatestHeight = 0;
    S32 depth = 0;
    S32 greatestDepth = 0;
    float heightScale;
    float depthScale;
    U32 read;
    bool hasElevations = false;
    GE2DPoint at;
    GE2DPoint from;
    GE2DPoint corner;
    EEUIFScenarioEditor *editor = gUIManager->GetScenarioEditor();
    U32 selection = ((UIComboBox *)editor->GetControlById(kMapElevationMap))->GetSelection();

    if (selection > 0) {
        elevationFile.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\" + "Elevation Maps\\");
        elevationFile.SetFile(UString(((UIComboBox *)editor->GetControlById(kMapElevationMap))->GetListBox()
                                          ->GetData(selection) + ".dat"));
        sizeFile.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\" + "Elevation Maps\\");
        sizeFile.SetFile(UString(((UIComboBox *)editor->GetControlById(kMapElevationMap))->GetListBox()
                                          ->GetData(selection) + ".txt"));
        if (elevationFile.Open(kfsaRead) == keseOK) {
            if (sizeFile.Open(kfsaRead) == keseOK) {
                sizeFile.Read(line, sizeof(line), read);
                sscanf(line, "%d%d", &columns, &rows);
                if (rows * columns > 0) {
                    U32 size = rows * columns * 2;
                    elevations = new short[rows * columns];
                    memset(elevations, 0, size);
                    elevationFile.Read((unsigned char *)elevations, size, read);
                    if (read == size) {
                        hasElevations = true;
                        mHeight = mWidth * rows / columns;
                        greatestDepth = ((UIEditBox *)editor->GetControlById(kMapGreatestDepth))->GetTextAsInt(0);
                        depth = ((UIEditBox *)editor->GetControlById(kMapDepth))->GetTextAsInt(0);
                        height = ((UIEditBox *)editor->GetControlById(kMapHeight))->GetTextAsInt(0);
                        greatestHeight = ((UIEditBox *)editor->GetControlById(kMapGreatestHeight))->GetTextAsInt(0);
                    }
                }
                sizeFile.Close();
            }
            elevationFile.Close();
        }
    }

    EEMap *theMap = new EEMap(mWidth, mHeight, playerCount, mTerrain);
    ES_VERIFY_AT(EE_FILE, 246, theMap);
    EEWorld::DAT_00918300.FUN_0053229a(theMap);
    if (hasElevations) {
        U32 x;
        U32 y;
        U32 size;

        heightScale = (float)greatestHeight == 0.0f ? 0.0f : UMAbs(height / (float)greatestHeight);
        depthScale = (float)greatestDepth == 0.0f ? 0.0f : UMAbs(depth / (float)greatestDepth);
        toElevations.Rotate(-0.7853982f, 0.0f, 0.0f);
        toElevations.Scale(1.0f, -((rows - 1.0f) / (mHeight * SQRT_2)), 1.0f);
        from.SetXY(0.0f, (float)mHeight);
        toElevations.Apply(from, corner);
        toElevations.Translate(-corner.GetX(), -corner.GetY(), 0.0f);
        toElevations.Scale((columns - 1.0f) / (mWidth * SQRT_2), 1.0f, 1.0f);
        size = theMap->GetSize();
        for (x = 0; x < size; x++) {
            for (y = 0; y < size; y++) {
                if (theMap->GetTerrainMesh().GetIsValidPoint(x, y)) {
                    from.SetXY((float)x, (float)y);
                    toElevations.Apply(from, at);
                    U32 column = URound(at.GetX()) > 0 ? URound(at.GetX()) : 0;
                    column = column < columns - 1 ? column : columns - 1;
                    U32 row = URound(at.GetY()) > 0 ? URound(at.GetY()) : 0;
                    row = row < rows - 1 ? row : rows - 1;
                    float z = elevations[row * columns + column];
                    if (z < 0.0f) {
                        z = z * depthScale;
                        if (z < (float)-depth)
                            z = (float)-depth;
                    } else {
                        z = z * heightScale;
                        if (z > (float)height)
                            z = (float)height;
                    }
                    if (z < 0.0f && z > -0.1f)
                        z = 0.0f;
                    theMap->GetTerrainMesh().SetZ(x, y, z);
                }
            }
        }
        for (x = 0; x < size; x++) {
            for (y = 0; y < size; y++) {
                if (theMap->GetTerrainMesh().GetIsValidPoint(x, y)) {
                    theMap->GetTerrainMesh().ComputeVertexNormal(x, y);
                    if (theMap->GetTerrainMesh().GetIsValidTile(x, y)) {
                        float lowest = theMap->GetTerrainMesh().GetZ(x, y) < theMap->GetTerrainMesh().GetZ(x + 1, y) ? theMap->GetTerrainMesh().GetZ(x, y) : theMap->GetTerrainMesh().GetZ(x + 1, y);
                        lowest = lowest < theMap->GetTerrainMesh().GetZ(x, y + 1) ? lowest : theMap->GetTerrainMesh().GetZ(x, y + 1);
                        lowest = lowest < theMap->GetTerrainMesh().GetZ(x + 1, y + 1) ? lowest : theMap->GetTerrainMesh().GetZ(x + 1, y + 1);
                        theMap->GetTerrainMesh().SetIsWater(x, y, lowest < 0.0f);
                        theMap->GetTile(x, y)->mHeight = lowest;
                    }
                }
            }
        }
        for (x = 0; x < size; x++)
            for (y = 0; y < size; y++)
                if (theMap->GetTerrainMesh().GetIsValidTile(x, y))
                    theMap->GetTerrainMesh().ComputeShorelines(x, y);
        for (x = 0; x < size; x++) {
            for (y = 0; y < size; y++) {
                if (!theMap->GetTerrainMesh().GetIsValidPoint(x, y))
                    continue;
                float z = theMap->GetTerrainMesh().GetZ(x, y);
                if (z < 0.0f) {
                    if (theMap->GetTerrainMesh().GetIsValidTile(x, y))
                        theMap->FUN_00512d13(x, y, kTerrainShallows);
                    float highest = 0.0f;
#define CONSIDER(x, y) \
    if (theMap->GetTerrainMesh().GetIsValidPoint(x, y) && highest <= theMap->GetTerrainMesh().GetZ(x, y)) \
        highest = theMap->GetTerrainMesh().GetZ(x, y)
                    CONSIDER(x - 1, y + 1);
                    CONSIDER(x, y + 1);
                    CONSIDER(x + 1, y + 1);
                    CONSIDER(x - 1, y);
                    CONSIDER(x + 1, y);
                    CONSIDER(x - 1, y - 1);
                    CONSIDER(x, y - 1);
                    CONSIDER(x + 1, y - 1);
#undef CONSIDER
                    if (-z > highest)
                        theMap->GetTerrainMesh().SetWaterColorSet(x, y);
                }
            }
        }
        theMap->FUN_00512fb0(0, theMap->GetSize(), 0, theMap->GetSize());
    }
}
