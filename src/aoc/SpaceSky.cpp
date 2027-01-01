#include "SpaceSky.h"

#include "../ee/Class_0052aa81.h"
#include "../ee/EEMap.h"
#include "../ee/EERenderObject.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETextureManager.h"

enum { kSides = 6, kShellPoints = kSides * 4, kShellPolygons = kSides * 2 };

static const float kShellDistance = 10000.0f;       // from the map's edge
static const float kShellTop = 5000.0f;
static const float kShellBottom = -4500.0f;
static const float kInnerScale = 0.25f;             // the inner one, drawn over the other: the stars' depth
static const float kRepeats = 6.0f;                 // of the texture, on each side

// A side's four points: which corner of the map, and whether it's above. The top, four sides, the bottom
static const struct {
    unsigned mCorner;                               // left, top, right, bottom, as the map is seen
    bool mIsTop;
} kShell[kShellPoints] = {
    { 3, true }, { 2, true }, { 1, true }, { 0, true },
    { 3, true }, { 0, true }, { 0, false }, { 3, false },
    { 1, true }, { 2, true }, { 2, false }, { 1, false },
    { 0, true }, { 1, true }, { 1, false }, { 0, false },
    { 2, true }, { 3, true }, { 3, false }, { 2, false },
    { 0, false }, { 1, false }, { 2, false }, { 3, false },
};

static GEModel *sOuter;
static GEModel *sInner;
static GETexture *sStars;

static GETextureDescription DescribeTexture(unsigned depth)
{
    GETextureDescription description;
    description.mPixelDepth = depth;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    return description;
}

static GEModel *CreateShell(const char *name, unsigned firstCoordinate)
{
    static const float kCoordinates[4][2] = { { 0.0f, 0.0f }, { kRepeats, 0.0f }, { kRepeats, kRepeats }, { 0.0f, kRepeats } };
    GEModel *model = gModelManager->CreateModel(kShellPolygons, kShellPoints, 1, 0, 1, 0, UString(name), kVertexArrayColored);
    GEColor white(1.0f, 1.0f, 1.0f);

    model->Reference();
    model->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    model->GetMaterial(0)->SetPolygonRangeLength(kShellPolygons, 0);
    model->GetMaterial(0)->SetVertexStartingIndex(0);
    model->GetMaterial(0)->SetVertexRangeLength(kShellPoints);
    for (unsigned side = 0; side < kSides; side++) {
        for (unsigned i = 0; i < 2; i++) {
            model->GetPolygonArray(0)->SetVertexIndex1(side * 2 + i, side * 4);
            model->GetPolygonArray(0)->SetVertexIndex2(side * 2 + i, side * 4 + 1 + i);
            model->GetPolygonArray(0)->SetVertexIndex3(side * 2 + i, side * 4 + 2 + i);
        }
        for (unsigned i = 0; i < 4; i++) {
            const float *at = kCoordinates[(firstCoordinate + i) % 4];
            model->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(at[0], at[1]), side * 4 + i);
            model->GetVertexArray(0)->SetColor(white, side * 4 + i);
            model->GetVertexArray(0)->SetOpacity(1.0f, side * 4 + i);
        }
    }
    model->SetTexture(sStars, DAT_00918ea8.mValues.mScreenID);
    return model;
}

void SpaceSky::Update()
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    if (sOuter == NULL) {
        sStars = gTextureManager->LoadTexture(UString("textures\\stars"),
                                              DescribeTexture(DAT_00919794->GetScreen(DAT_00918ea8.mValues.mScreenID)->Get32BitTextureSupport() ? 32 : 16));
        if (sStars != NULL) {
            sStars->Reference();
            sStars->SetStageAlphaMode(kStageModulate, kAllStages);
            sStars->SetStageColorMode(kStageModulate, kAllStages);
            sStars->SetStageMinFilterMode(kFilterLinear, kAllStages);
            sStars->SetStageMagFilterMode(kFilterLinear, kAllStages);
            sStars->SetStageMipMapBias(0.0f, kAllStages);
            sStars->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
            sStars->SetStageMipFilterMode(DAT_00918ea8.mValues.mTrilinearFilter ? kFilterBest : kFilterPoint, kAllStages);
        }
        sOuter = CreateShell("outer star model", 0);
        sInner = CreateShell("inner star model", 2);
    }

    float across = (float)map->mSize;
    float playable = (float)map->mPlayableWidth;
    const float corners[4][2] = {
        { -kShellDistance, across - playable }, { playable, across + kShellDistance },
        { across + kShellDistance, playable }, { across - playable, -kShellDistance },
    };
    for (unsigned i = 0; i < kShellPoints; i++) {
        GE3DPoint point(corners[kShell[i].mCorner][0], corners[kShell[i].mCorner][1], kShell[i].mIsTop ? kShellTop : kShellBottom);
        sOuter->GetVertexArray(0)->SetPoint(point, i);
        sInner->GetVertexArray(0)->SetPoint(GE3DPoint(point.GetX() * kInnerScale, point.GetY() * kInnerScale, point.GetZ() * kInnerScale), i);
    }
    sOuter->ComputeModelNormals();
    sOuter->ComputeBoundingVolumes();
    sInner->ComputeModelNormals();
    sInner->ComputeBoundingVolumes();
}

void SpaceSky::Draw(unsigned screen, bool hasInner)
{
    if (sOuter == NULL)
        return;
    DAT_00919794->DrawSky(sOuter, screen, 1.0f, false);
    if (hasInner) {
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        DAT_00919794->DrawSky(sInner, screen, 1.0f, false);
    }
}

void SpaceSky::Release()
{
    if (sOuter == NULL)
        return;
    sOuter->Dereference();
    sInner->Dereference();
    if (sStars != NULL)
        sStars->Dereference();
    sOuter = sInner = NULL;
    sStars = NULL;
}

void SpaceSky::GiveCliffTextures()
{
    static const char *const kNames[] = {
        "textures\\spacecliff_1", "textures\\spacecliff_2", "textures\\spacecliff_3", "textures\\spacecliff_4", "textures\\spacecliff_5",
        "textures\\spacecliff_6", "textures\\spacecliff_7", "textures\\spacecliff_8", "textures\\cliffedge_1", "textures\\cliffedge_2",
        "textures\\cliffedge_3", "textures\\cliffedge_4", "textures\\cliffedge_5",
    };
    static std::vector<GETexture *> textures;       // they stay, as the ground's do

    if (EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().NumSpaceCliffTextures() != 0)
        return;
    for (unsigned i = textures.size(); i < sizeof(kNames) / sizeof(kNames[0]); i++) {
        GETexture *texture = gTextureManager->LoadTexture(UString(kNames[i]), DescribeTexture(16));
        if (texture == NULL)
            return;
        texture->SetStageAlphaMode(kStageModulate, kAllStages);
        texture->SetStageColorMode(kStageModulate, kAllStages);
        texture->Reference();
        textures.push_back(texture);
    }
    EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().SetSpaceCliffTextures(textures);
}
