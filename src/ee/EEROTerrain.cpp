#define GERECTANGLE_ASSIGN_IMPORTED
#include "Class_0052aa81.h"
#include "Class_005900bb.h"
#include "EEROTerrain.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETextureManager.h"
#include "../lle/TSLocks.h"
#include "../lle/UMath.h"
#include "EEAmbientSoundManager.h"
#include "EEMap.h"
#include "EEPlayer.h"
#ifdef PORT
#include "../aoc/SpaceSky.h"
#include "EEROUnits.h"
#endif
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#define EE_FILE "C:\\sssi development\\Empire Earth\\Graphics Thread\\EEROTerrain.cpp"

const float kSkyRearDistance = 20000.0f;
// From the map's edge to the sky's corners, its height, and that of the rings where its colour
// changes. Not constants, as the original has them within its instructions
#define SKY_DISTANCE 10000.0f
#define SKY_TOP 10000.0f
#define SKY_HIGH 1000.0f
#define SKY_LOW 150.0f
#define SKY_BOTTOM -4500.0f
const float kCloudDistance = 3000.0f;               // from the map's edge to where the clouds are gone,
const float kCloudEdge = 1500.0f;                   // which takes so much
const float kCloudHeight = 200.0f;
const float kCloudSize = 4000.0f;                   // of the texture
const float kHighlightOpacity = 0.5f;
const U32 kGridSizes = 16;

static GEColor DAT_00912c48(1.0f, 1.0f, 1.0f);    // a highlight's: white
static GETextureCoordinate DAT_00912c40(0.0f, 0.0f);    // not used
GEColor DAT_00912910[kSkyRingCount][kTimesOfDay];
std::vector<GEGridLine<S32> > DAT_00912900;
GETexture *gAreaEffectTexture;
GETexture *gCircleAreaEffectTexture;
GEModel *EEROTerrain::DAT_00912c5c;
GEModel *EEROTerrain::DAT_00912c60;
GETexture *sCloudTexture;

EEROTerrain::EEROTerrain()
{
    mGridSize = 0;
}

EEROTerrain::~EEROTerrain()
{
}

void EEROTerrain::FUN_00506fb9()
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    FUN_0050130d();
    FUN_00509219();
#ifdef PORT
    if (map->GetTerrainMesh().GetIsSpaceMap()) {
        SpaceSky::Update();
        DAT_008d2a80 = GEColor(0.0f, 0.0f, 0.0f);   // the fog's
    } else
#endif
    if (DAT_00918ea8.mValues.mDisplayClouds)
        FUN_00508a49();
    FUN_00503a7f();
    map->GetTerrainMesh().UpdateFogOfWar(EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown465 || DAT_0091986c);
    DAT_00912900 = EEWorld::DAT_00918300.GetMap()->mUnknown1816c0;
}

void EEROTerrain::FUN_00507029()
{
    GEColor white(1.0f, 1.0f, 1.0f);
    GETextureDescription description;
    U32 i;

    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    {
        UString name("cloud layer model");

        DAT_00912c60 = gModelManager->CreateModel(10, 8, 1, 0, 1, 0, name, kVertexArrayColored);
    }
    DAT_00912c60->Reference();
    DAT_00912c60->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    DAT_00912c60->GetMaterial(0)->SetPolygonRangeLength(10, 0);
    DAT_00912c60->GetMaterial(0)->SetVertexStartingIndex(0);
    DAT_00912c60->GetMaterial(0)->SetVertexRangeLength(8);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(0, 1);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(0, 4);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(1, 4);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(1, 1);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(1, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(2, 2);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(2, 0);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(2, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(3, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(3, 0);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(3, 4);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(4, 3);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(4, 2);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(4, 7);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(5, 7);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(5, 2);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(5, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(6, 1);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(6, 3);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(6, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(7, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(7, 3);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(7, 7);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(8, 4);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(8, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(8, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(9, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(9, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(9, 7);
    for (i = 0; i < 8; i++)
        DAT_00912c60->GetVertexArray(0)->SetColor(white, i);
    for (i = 0; i < 4; i++)
        DAT_00912c60->GetVertexArray(0)->SetOpacity(0.0f, i);
    for (i = 4; i < 8; i++)
        DAT_00912c60->GetVertexArray(0)->SetOpacity(1.0f, i);
    description.mMipLevelsToDrop = DAT_00918ea8.mValues.mMIPLevelsToDrop;
    description.mPixelDepth = 32;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mVolatility = 1;
    description.mPixelDepth = DAT_00919794->GetScreen(DAT_00918ea8.mValues.mScreenID)->Get32BitTextureSupport() ? 32 : 16;
    {
        UString name("textures\\fx_cloudtexture");

        sCloudTexture = gTextureManager->LoadTexture(name, description);
    }
    ES_VERIFY_AT(EE_FILE, 223, sCloudTexture != NULL);
    sCloudTexture->Reference();
    sCloudTexture->SetStageAlphaMode(kStageModulate, kAllStages);
    sCloudTexture->SetStageColorMode(kStageModulate, kAllStages);
    sCloudTexture->SetStageMinFilterMode(kFilterLinear, kAllStages);
    sCloudTexture->SetStageMagFilterMode(kFilterLinear, kAllStages);
    sCloudTexture->SetStageMipMapBias(0.0f, kAllStages);
    sCloudTexture->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    if (DAT_00918ea8.mValues.mTrilinearFilter)
        sCloudTexture->SetStageMipFilterMode(kFilterBest, kAllStages);
    else
        sCloudTexture->SetStageMipFilterMode(kFilterPoint, kAllStages);
    DAT_00912c60->SetTexture(sCloudTexture, DAT_00918ea8.mValues.mScreenID);
}

void EEROTerrain::FUN_0050750a()
{
    GETextureDescription description;
    U32 i;
    U32 j;

    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    {
        UString name("sky model");

        DAT_00912c5c = gModelManager->CreateModel(36, 20, 1, 0, 1, 0, name, kVertexArrayColored);
    }
    DAT_00912c5c->Reference();
    for (i = 0, j = 0; i < 24; j++) {
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(i, j);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(i, j + 1);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(i, j + 5);
        i++;
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(i, j);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(i, j + 5);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(i, j + 4);
        i++;
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(i, j + 4);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(i, j + 5);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(i, j + 9);
        i++;
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(i, j + 4);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(i, j + 9);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(i, j + 8);
        i++;
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(i, j + 8);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(i, j + 9);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(i, j + 13);
        i++;
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(i, j + 8);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(i, j + 13);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(i, j + 12);
        i++;
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(i, j + 12);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(i, j + 13);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(i, j + 17);
        i++;
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(i, j + 12);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(i, j + 17);
        DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(i, j + 16);
        i++;
    }
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(24, 3);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(24, 0);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(24, 4);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(25, 3);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(25, 4);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(25, 7);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(26, 7);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(26, 4);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(26, 8);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(27, 7);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(27, 8);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(27, 11);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(28, 11);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(28, 8);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(28, 12);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(29, 11);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(29, 12);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(29, 15);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(30, 15);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(30, 12);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(30, 16);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(31, 15);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(31, 16);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(31, 19);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(32, 16);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(32, 17);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(32, 18);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(33, 16);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(33, 18);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(33, 19);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(34, 0);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(34, 3);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(34, 2);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex1(35, 0);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex2(35, 2);
    DAT_00912c5c->GetPolygonArray(0)->SetVertexIndex3(35, 1);
    DAT_00912c5c->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    DAT_00912c5c->GetMaterial(0)->SetPolygonRangeLength(36, 0);
    DAT_00912c5c->GetMaterial(0)->SetVertexStartingIndex(0);
    DAT_00912c5c->GetMaterial(0)->SetVertexRangeLength(20);
    DAT_00912910[0][0] = GEColor(0.773f, 0.255f, 0.051f);
    DAT_00912910[0][1] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[0][2] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[0][3] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[0][4] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[0][5] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[0][6] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[0][7] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[0][8] = GEColor(0.773f, 0.255f, 0.051f);
    DAT_00912910[0][9] = GEColor(0.047f, 0.22f, 0.373f);
    DAT_00912910[0][10] = GEColor(0.023f, 0.11f, 0.185f);
    DAT_00912910[0][11] = GEColor(0.023f, 0.11f, 0.185f);
    DAT_00912910[0][12] = GEColor(0.023f, 0.11f, 0.185f);
    DAT_00912910[0][13] = GEColor(0.023f, 0.11f, 0.185f);
    DAT_00912910[0][14] = GEColor(0.023f, 0.11f, 0.185f);
    DAT_00912910[0][15] = GEColor(0.047f, 0.22f, 0.373f);
    DAT_00912910[0][16] = GEColor(0.773f, 0.255f, 0.051f);
    DAT_00912910[1][0] = GEColor(0.941f, 0.69f, 0.259f);
    DAT_00912910[1][1] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[1][2] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[1][3] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[1][4] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[1][5] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[1][6] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[1][7] = GEColor(0.698f, 0.894f, 0.984f);
    DAT_00912910[1][8] = GEColor(0.941f, 0.69f, 0.259f);
    DAT_00912910[1][9] = GEColor(0.023f, 0.11f, 0.185f);
    DAT_00912910[1][10] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[1][11] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[1][12] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[1][13] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[1][14] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[1][15] = GEColor(0.023f, 0.11f, 0.185f);
    DAT_00912910[1][16] = GEColor(0.941f, 0.69f, 0.259f);
    DAT_00912910[2][0] = GEColor(0.302f, 0.267f, 0.349f);
    DAT_00912910[2][1] = GEColor(0.2f, 0.29f, 0.659f);
    DAT_00912910[2][2] = GEColor(0.2f, 0.29f, 0.659f);
    DAT_00912910[2][3] = GEColor(0.2f, 0.29f, 0.659f);
    DAT_00912910[2][4] = GEColor(0.2f, 0.29f, 0.659f);
    DAT_00912910[2][5] = GEColor(0.2f, 0.29f, 0.659f);
    DAT_00912910[2][6] = GEColor(0.2f, 0.29f, 0.659f);
    DAT_00912910[2][7] = GEColor(0.2f, 0.29f, 0.659f);
    DAT_00912910[2][8] = GEColor(0.302f, 0.267f, 0.349f);
    DAT_00912910[2][9] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[2][10] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[2][11] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[2][12] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[2][13] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[2][14] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[2][15] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[2][16] = GEColor(0.302f, 0.267f, 0.349f);
    DAT_00912910[3][0] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[3][1] = GEColor(0.1f, 0.15f, 0.325f);
    DAT_00912910[3][2] = GEColor(0.1f, 0.15f, 0.325f);
    DAT_00912910[3][3] = GEColor(0.1f, 0.15f, 0.325f);
    DAT_00912910[3][4] = GEColor(0.1f, 0.15f, 0.325f);
    DAT_00912910[3][5] = GEColor(0.1f, 0.15f, 0.325f);
    DAT_00912910[3][6] = GEColor(0.1f, 0.15f, 0.325f);
    DAT_00912910[3][7] = GEColor(0.1f, 0.15f, 0.325f);
    DAT_00912910[3][8] = GEColor(0.008f, 0.031f, 0.125f);
    DAT_00912910[3][9] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[3][10] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[3][11] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[3][12] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[3][13] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[3][14] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[3][15] = GEColor(0.0f, 0.0f, 0.0f);
    DAT_00912910[3][16] = GEColor(0.008f, 0.031f, 0.125f);
    if (DAT_00918ea8.mValues.mDisplayClouds)
        FUN_00507029();
    description.mPixelDepth = 16;
    description.mHasAlpha = false;
    description.mCreateMIPMaps = false;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    {
        UString name("textures\\AreaEffect");

        gAreaEffectTexture = gTextureManager->LoadTexture(name, description);
    }
    ES_VERIFY_AT(EE_FILE, 465, gAreaEffectTexture != NULL);
    gAreaEffectTexture->Reference();
    gAreaEffectTexture->SetStageAlphaMode(kStageModulate, kAllStages);
    gAreaEffectTexture->SetStageColorMode(kStageModulate, kAllStages);
    gAreaEffectTexture->SetStageMinFilterMode(kFilterPoint, kAllStages);
    gAreaEffectTexture->SetStageMagFilterMode(kFilterPoint, kAllStages);
    gAreaEffectTexture->SetStageMipFilterMode(kFilterPoint, kAllStages);
    gAreaEffectTexture->SetStageMipMapBias(0.0f, kAllStages);
    gAreaEffectTexture->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    description.mPixelDepth = 16;
    description.mHasAlpha = false;
    description.mCreateMIPMaps = false;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    {
        UString name("textures\\CircleAreaEffect");

        gCircleAreaEffectTexture = gTextureManager->LoadTexture(name, description);
    }
    ES_VERIFY_AT(EE_FILE, 488, gCircleAreaEffectTexture != NULL);
    gCircleAreaEffectTexture->Reference();
    gCircleAreaEffectTexture->SetStageAlphaMode(kStageModulate, kAllStages);
    gCircleAreaEffectTexture->SetStageColorMode(kStageModulate, kAllStages);
    gCircleAreaEffectTexture->SetStageMinFilterMode(kFilterPoint, kAllStages);
    gCircleAreaEffectTexture->SetStageMagFilterMode(kFilterPoint, kAllStages);
    gCircleAreaEffectTexture->SetStageMipFilterMode(kFilterPoint, kAllStages);
    gCircleAreaEffectTexture->SetStageMipMapBias(0.0f, kAllStages);
    gCircleAreaEffectTexture->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
}

void EEROTerrain::FUN_005067d4()
{
}

void EEROTerrain::FUN_00508390()
{
    GERectangle rectangle;
    U2DRectangle<S32> area;
    EEEffect::List::iterator list;
    std::deque<EEEffect *>::iterator effect;
    float alphaTestingRefValue = DAT_00919794->GetAlphaTestingRefValue(DAT_00918ea8.mValues.mScreenID);
    S32 lineCount = DAT_009128b0.size();
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    U32 alphaTesting = DAT_00919794->GetAlphaTesting(screen);

#ifdef PORT
    EEROUnits::DrawShadows();
#endif
#ifdef PORT
    // the stars first: the ground has holes, and what isn't explored of them is darkened
    bool isSpace = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsSpaceMap();

    if (isSpace) {
        float rear = DAT_008d2768.GetRearClippingDistance();

        DAT_00919794->SetZCompare(kCompareLessEqual, screen);
        DAT_00919794->SetAlphaTesting(0, screen);
        DAT_00919794->SetShadingColorSource(kShadingColorVertex, screen);
        DAT_00919794->SetCulling(kCullNone);
        DAT_00919794->SetFog(0, screen);
        DAT_00919794->SetBlending(kBlendOne, kBlendZero, screen);
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
        FUN_0050496b();
        DAT_008d2768.SetRearClippingDistance(kSkyRearDistance);
        DAT_008d2768.SetDepthRange(1.0f, 1.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        SpaceSky::Draw(screen, DAT_00918ea8.mValues.mDisplayClouds);
        DAT_008d2768.SetRearClippingDistance(rear);
        DAT_008d2768.SetDepthRange(0.0f, 1.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
    }
#endif
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    DAT_00919794->SetAlphaTesting(0, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorVertex, screen);
    DAT_00919794->SetCulling(kCullNone);
    FUN_00504881();
    FUN_005047b2();
#ifdef PORT
    EEROUnits::UseShadows(true);
#endif
    DAT_00919794->Draw(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh(), screen, DAT_00918ea8.mValues.mUnknown5b5);
#ifdef PORT
    EEROUnits::UseShadows(false);
#endif

    // the sky, at the far end of the z-buffer
    DAT_00919794->SetFog(0, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendZero, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    FUN_0050496b();

    float rearDistance = DAT_008d2768.GetRearClippingDistance();

    DAT_008d2768.SetRearClippingDistance(kSkyRearDistance);
    DAT_008d2768.SetDepthRange(1.0f, 1.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
#ifdef PORT
    if (!isSpace)
#endif
    DAT_00919794->DrawSky(DAT_00912c5c, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
#ifdef PORT
    if (DAT_00918ea8.mValues.mDisplayClouds && !isSpace) {
#else
    if (DAT_00918ea8.mValues.mDisplayClouds) {
#endif
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        FUN_00504915();
        DAT_00919794->DrawSky(DAT_00912c60, screen, 1.0f, false);
    }
    DAT_008d2768.SetRearClippingDistance(rearDistance);
    DAT_008d2768.SetDepthRange(0.0f, 1.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetCulling(kCullCounterclockwise);

    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetZBuffer(0, DAT_00918ea8.mValues.mScreenID);
    if (gUIManager->mUnknown130 != NULL) {
        Class_005900bb *&edited = gUIManager->mUnknown130->mBrush;

        rectangle = edited->mArea;
        if (edited->mIsShown) {
            area.SetLeft(UMFloor(rectangle.GetLeft()));
            area.SetTop(UMFloor(rectangle.GetTop()));
            area.SetRight(UMFloor(rectangle.GetRight()));
            area.SetBottom(UMFloor(rectangle.GetBottom()));
            DAT_00919794->DrawTerrainHighlight(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh(), area, DAT_00918ea8.mValues.mScreenID,
                                               DAT_00918ea8.mValues.mUnknown5b5, DAT_00912c48, kHighlightOpacity);
        }
    }
    if (EEWorld::DAT_00918300.GetMap()->GetHighlights().size() > 0) {
        EEWorld::DAT_00918300.GetMap()->mCriticalSectionForColoredRectangles->Enter();
        for (S32 i = EEWorld::DAT_00918300.GetMap()->GetHighlights().size() - 1; i >= 0; i--) {
            RTSHighlight &highlight = EEWorld::DAT_00918300.GetMap()->GetHighlights()[i];

            if (highlight.mOpacity != 0.0f)
                DAT_00919794->DrawTerrainHighlight(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh(), highlight.mArea,
                                                   DAT_00918ea8.mValues.mScreenID, DAT_00918ea8.mValues.mUnknown5b5, highlight.mColor, highlight.mOpacity);
            else
                EEWorld::DAT_00918300.GetMap()->GetHighlights().erase(
                    EEWorld::DAT_00918300.GetMap()->GetHighlights().begin() + i);
        }
        EEWorld::DAT_00918300.GetMap()->mCriticalSectionForColoredRectangles->Leave();
    }

    // before all that has a depth
    DAT_008d2768.SetDepthRange(0.0f, 0.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendZero, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetZCompare(kCompareLess, screen);
    if (mGridSize >= 1)
        DAT_00919794->DrawTerrainGrid(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh(), screen, DAT_00918ea8.mValues.mUnknown5b5);
    if (DAT_00912900.size() > 0)
        DAT_00919794->DrawGridLines(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh(), DAT_00912900, gAreaEffectTexture,
                                    DAT_008d2b90, screen, DAT_00918ea8.mValues.mUnknown5b5);
    for (S32 line = 0; line < lineCount; line++)
        DAT_00919794->Draw3DLine(DAT_009128b0[line].mPoints, DAT_009128b0[line].mTexture, DAT_009128b0[line].mWidth, screen, false);
    DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    for (list = DAT_008d2c78[kEffectsWithTerrain].begin(); list != DAT_008d2c78[kEffectsWithTerrain].end(); ++list) {
        EEEffect::FUN_004f842f((*list).first);
        for (effect = (*list).second.begin(); effect != (*list).second.end(); ++effect)
            (*effect)->Slot10();
        EEEffect::FUN_004f9716();
        EEEffect::FUN_004f8c2b();
    }
    DAT_008d2768.SetDepthRange(0.0f, 1.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetAlphaTesting(alphaTesting, screen);
    DAT_00919794->SetAlphaTestingRefValue(alphaTestingRefValue, DAT_00918ea8.mValues.mScreenID);
}

void EEROTerrain::FUN_0050dc3a()
{
}

void EEROTerrain::FUN_005089c2(bool isBackwards)
{
    if (isBackwards) {
        if (mGridSize == 0)
            mGridSize = kGridSizes - 1;
        else
            mGridSize--;
    } else {
        if (mGridSize == kGridSizes - 1)
            mGridSize = 0;
        else
            mGridSize++;
    }
}

void EEROTerrain::FUN_005089ee()
{
#ifdef PORT
    SpaceSky::Release();
#endif
    DAT_00912c5c->Dereference();
    if (DAT_00912c60 != NULL)
        DAT_00912c60->Dereference();
    DAT_00912c60 = NULL;
    if (sCloudTexture != NULL)
        sCloudTexture->Dereference();
    sCloudTexture = NULL;
    gAreaEffectTexture->Dereference();
    gAreaEffectTexture = NULL;
    gCircleAreaEffectTexture->Dereference();
    gCircleAreaEffectTexture = NULL;
}

void EEROTerrain::FUN_00508a49()
{
    GETextureCoordinate innerLeft;
    GETextureCoordinate innerTop;
    GETextureCoordinate innerRight;
    GETextureCoordinate innerBottom;
    GETextureCoordinate left;
    GETextureCoordinate top;
    GETextureCoordinate right;
    GETextureCoordinate bottom;
    GE3DPoint first;
    GE3DPoint second;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    KEPT offset = DAT_00912540.mUnknown7c;
    float distance;

    if (DAT_00912c60 == NULL)
        FUN_00507029();
    float across = (KEPT)map->mSize;
    float playable = (KEPT)map->mPlayableWidth;
    GE2DPoint leftCorner(0.0f, across - playable - 1.0f);
    GE2DPoint topCorner(playable + 1.0f, across);
    GE2DPoint bottomCorner(across - playable - 1.0f, 0.0f);
    GE2DPoint rightCorner(across, playable + 1.0f);
    bottomCorner.SetX(bottomCorner.GetX() + 1.0f);
    leftCorner.SetY(leftCorner.GetY() + 1.0f);
    topCorner -= GE2DPoint(1.0f, 0.0f);
    rightCorner -= GE2DPoint(0.0f, 1.0f);
    distance = kCloudDistance + kCloudEdge;
    DAT_00912c60->GetVertexArray(0)->SetPoint(GE3DPoint(-distance, leftCorner.GetY(), kCloudHeight), 0);
    DAT_00912c60->GetVertexArray(0)->SetPoint(GE3DPoint(topCorner.GetX(), topCorner.GetY() + distance, kCloudHeight), 1);
    DAT_00912c60->GetVertexArray(0)->SetPoint(GE3DPoint(bottomCorner.GetX(), -distance, kCloudHeight), 2);
    DAT_00912c60->GetVertexArray(0)->SetPoint(GE3DPoint(rightCorner.GetX() + distance, rightCorner.GetY(), kCloudHeight), 3);
    distance = kCloudDistance;
    DAT_00912c60->GetVertexArray(0)->SetPoint(GE3DPoint(-distance, leftCorner.GetY(), kCloudHeight), 4);
    DAT_00912c60->GetVertexArray(0)->SetPoint(GE3DPoint(topCorner.GetX(), topCorner.GetY() + distance, kCloudHeight), 5);
    DAT_00912c60->GetVertexArray(0)->SetPoint(GE3DPoint(bottomCorner.GetX(), -distance, kCloudHeight), 6);
    DAT_00912c60->GetVertexArray(0)->SetPoint(GE3DPoint(rightCorner.GetX() + distance, rightCorner.GetY(), kCloudHeight), 7);
    DAT_00912c60->ComputeModelNormals();
    DAT_00912c60->ComputeBoundingVolumes();
    DAT_00912c60->GetVertexArray(0)->GetPoint(first, 0);
    DAT_00912c60->GetVertexArray(0)->GetPoint(second, 1);

    float width = first.DistanceTo(second);

    DAT_00912c60->GetVertexArray(0)->GetPoint(first, 0);
    DAT_00912c60->GetVertexArray(0)->GetPoint(second, 2);

    float height = first.DistanceTo(second);

    DAT_00912c60->GetVertexArray(0)->GetPoint(first, 4);
    DAT_00912c60->GetVertexArray(0)->GetPoint(second, 5);

    float uEdge = (1.0f - first.DistanceTo(second) / width) * 0.5f;

    DAT_00912c60->GetVertexArray(0)->GetPoint(first, 4);
    DAT_00912c60->GetVertexArray(0)->GetPoint(second, 6);

    KEPT vEdge = (1.0f - first.DistanceTo(second) / height) * 0.5f;
    KEPT scale = 1.0f / kCloudSize;

    width = scale * width;
    height = scale * height;
    uEdge = uEdge * width;
    vEdge = (float)(vEdge * height);
    if (offset >= 1.0f) {
        offset = offset - UMFloor(offset);
        DAT_00912540.mUnknown7c = offset;
    }
    left.SetU(offset);
    left.SetV(offset);
    top.SetU(width + offset);
    top.SetV(offset);
    bottom.SetU(offset);
    bottom.SetV(height + offset);
    right.SetU(width + offset);
    right.SetV(height + offset);
    innerLeft.SetU(uEdge + offset);
    innerLeft.SetV(vEdge + offset);
    innerTop.SetU(width - uEdge + offset);
    innerTop.SetV(vEdge + offset);
    innerBottom.SetU(uEdge + offset);
    innerBottom.SetV(height - vEdge + offset);
    innerRight.SetU(width - uEdge + offset);
    innerRight.SetV(height - vEdge + offset);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(0, 1);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(0, 4);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(1, 4);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(1, 1);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(1, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(2, 2);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(2, 0);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(2, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(3, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(3, 0);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(3, 4);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(4, 3);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(4, 2);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(4, 7);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(5, 7);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(5, 2);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(5, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(6, 1);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(6, 3);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(6, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(7, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(7, 3);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(7, 7);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(8, 4);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(8, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(8, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex1(9, 6);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex2(9, 5);
    DAT_00912c60->GetPolygonArray(0)->SetVertexIndex3(9, 7);
    DAT_00912c60->GetVertexArray(0)->SetTextureCoordinate(left, 0);
    DAT_00912c60->GetVertexArray(0)->SetTextureCoordinate(top, 1);
    DAT_00912c60->GetVertexArray(0)->SetTextureCoordinate(bottom, 2);
    DAT_00912c60->GetVertexArray(0)->SetTextureCoordinate(right, 3);
    DAT_00912c60->GetVertexArray(0)->SetTextureCoordinate(innerLeft, 4);
    DAT_00912c60->GetVertexArray(0)->SetTextureCoordinate(innerTop, 5);
    DAT_00912c60->GetVertexArray(0)->SetTextureCoordinate(innerBottom, 6);
    DAT_00912c60->GetVertexArray(0)->SetTextureCoordinate(innerRight, 7);
}

void EEROTerrain::FUN_00509219()
{
    GEColor top;
    GEColor high;
    GEColor low;
    GEColor horizon;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float time = DAT_00912540.mTimeOfDay * (kTimesOfDay - 1);
    float fraction = time - UMFloor(time);
    U32 index = UMFloorUnsigned(time);
    U32 next = index + 1;

    if (next > kTimesOfDay - 1)
        next = kTimesOfDay - 1;

    KEPT rest = 1.0f - fraction;

    top.SetRed(DAT_00912910[3][index].GetRed() * rest + DAT_00912910[3][next].GetRed() * fraction);
    top.SetGreen(DAT_00912910[3][index].GetGreen() * rest + DAT_00912910[3][next].GetGreen() * fraction);
    top.SetBlue(DAT_00912910[3][index].GetBlue() * rest + DAT_00912910[3][next].GetBlue() * fraction);
    high.SetRed(DAT_00912910[2][index].GetRed() * rest + DAT_00912910[2][next].GetRed() * fraction);
    high.SetGreen(DAT_00912910[2][index].GetGreen() * rest + DAT_00912910[2][next].GetGreen() * fraction);
    high.SetBlue(DAT_00912910[2][index].GetBlue() * rest + DAT_00912910[2][next].GetBlue() * fraction);
    low.SetRed(DAT_00912910[1][index].GetRed() * rest + DAT_00912910[1][next].GetRed() * fraction);
    low.SetGreen(DAT_00912910[1][index].GetGreen() * rest + DAT_00912910[1][next].GetGreen() * fraction);
    low.SetBlue(DAT_00912910[1][index].GetBlue() * rest + DAT_00912910[1][next].GetBlue() * fraction);
    horizon.SetRed(DAT_00912910[0][index].GetRed() * rest + DAT_00912910[0][next].GetRed() * fraction);
    horizon.SetGreen(DAT_00912910[0][index].GetGreen() * rest + DAT_00912910[0][next].GetGreen() * fraction);
    horizon.SetBlue(DAT_00912910[0][index].GetBlue() * rest + DAT_00912910[0][next].GetBlue() * fraction);
    DAT_008d2a80 = horizon;                         // the fog's
#ifdef PORT
    gSkyColor = high;
#endif
    DAT_00912c5c->GetVertexArray(0)->SetColor(top, 16);
    DAT_00912c5c->GetVertexArray(0)->SetColor(top, 17);
    DAT_00912c5c->GetVertexArray(0)->SetColor(top, 18);
    DAT_00912c5c->GetVertexArray(0)->SetColor(top, 19);
    DAT_00912c5c->GetVertexArray(0)->SetColor(high, 12);
    DAT_00912c5c->GetVertexArray(0)->SetColor(high, 13);
    DAT_00912c5c->GetVertexArray(0)->SetColor(high, 14);
    DAT_00912c5c->GetVertexArray(0)->SetColor(high, 15);
    DAT_00912c5c->GetVertexArray(0)->SetColor(low, 8);
    DAT_00912c5c->GetVertexArray(0)->SetColor(low, 9);
    DAT_00912c5c->GetVertexArray(0)->SetColor(low, 10);
    DAT_00912c5c->GetVertexArray(0)->SetColor(low, 11);
    DAT_00912c5c->GetVertexArray(0)->SetColor(horizon, 4);
    DAT_00912c5c->GetVertexArray(0)->SetColor(horizon, 5);
    DAT_00912c5c->GetVertexArray(0)->SetColor(horizon, 6);
    DAT_00912c5c->GetVertexArray(0)->SetColor(horizon, 7);
    DAT_00912c5c->GetVertexArray(0)->SetColor(horizon, 0);
    DAT_00912c5c->GetVertexArray(0)->SetColor(horizon, 1);
    DAT_00912c5c->GetVertexArray(0)->SetColor(horizon, 2);
    DAT_00912c5c->GetVertexArray(0)->SetColor(horizon, 3);
    float across = (KEPT)map->mSize;
    float playable = (KEPT)map->mPlayableWidth;
    GE2DPoint leftCorner(0.0f, across - playable - 1.0f);
    GE2DPoint topCorner(playable + 1.0f, across);
    GE2DPoint bottomCorner(across - playable - 1.0f, 0.0f);
    GE2DPoint rightCorner(across, playable + 1.0f);
    bottomCorner += GE2DPoint(1.0f, 0.0f);
    leftCorner += GE2DPoint(0.0f, 1.0f);
    topCorner -= GE2DPoint(1.0f, 0.0f);
    rightCorner -= GE2DPoint(0.0f, 1.0f);
    leftCorner.SetX(leftCorner.GetX() - SKY_DISTANCE);
    topCorner.SetY(topCorner.GetY() + SKY_DISTANCE);
    rightCorner.SetX(rightCorner.GetX() + SKY_DISTANCE);
    bottomCorner.SetY(bottomCorner.GetY() - SKY_DISTANCE);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(leftCorner.GetX(), leftCorner.GetY(), SKY_TOP), 16);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(topCorner.GetX(), topCorner.GetY(), SKY_TOP), 17);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(rightCorner.GetX(), rightCorner.GetY(), SKY_TOP), 18);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(bottomCorner.GetX(), bottomCorner.GetY(), SKY_TOP), 19);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(leftCorner.GetX(), leftCorner.GetY(), SKY_HIGH), 12);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(topCorner.GetX(), topCorner.GetY(), SKY_HIGH), 13);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(rightCorner.GetX(), rightCorner.GetY(), SKY_HIGH), 14);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(bottomCorner.GetX(), bottomCorner.GetY(), SKY_HIGH), 15);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(leftCorner.GetX(), leftCorner.GetY(), SKY_LOW), 8);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(topCorner.GetX(), topCorner.GetY(), SKY_LOW), 9);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(rightCorner.GetX(), rightCorner.GetY(), SKY_LOW), 10);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(bottomCorner.GetX(), bottomCorner.GetY(), SKY_LOW), 11);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(leftCorner.GetX(), leftCorner.GetY(), 0.0f), 4);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(topCorner.GetX(), topCorner.GetY(), 0.0f), 5);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(rightCorner.GetX(), rightCorner.GetY(), 0.0f), 6);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(bottomCorner.GetX(), bottomCorner.GetY(), 0.0f), 7);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(leftCorner.GetX(), leftCorner.GetY(), SKY_BOTTOM), 0);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(topCorner.GetX(), topCorner.GetY(), SKY_BOTTOM), 1);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(rightCorner.GetX(), rightCorner.GetY(), SKY_BOTTOM), 2);
    DAT_00912c5c->GetVertexArray(0)->SetPoint(GE3DPoint(bottomCorner.GetX(), bottomCorner.GetY(), SKY_BOTTOM), 3);
    DAT_00912c5c->ComputeModelNormals();
    DAT_00912c5c->ComputeBoundingVolumes();
}
