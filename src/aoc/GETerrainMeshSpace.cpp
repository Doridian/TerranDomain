// The Art of Conquest's space in the ground (lle-aoc:1002b8e8, 1002bd08, 1002c299, 1002d2a6): tiles without any, with a ragged
// edge and a cliff down into it where there is ground beside them. The original asks the map whether it is a space map; here
// each tile is asked, so that a map can have water, too.
#include "../lle/GETerrainMesh.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureOrder.h"
#include "../lle/GETextureSet.h"
#include "../lle/U2DFractal.h"
#include "../lle/UMath.h"

// Corners, in the order of the original's: top right, top left, bottom left, bottom right
enum { kCorners = 4 };
static const S32 kCornerAt[kCorners][2] = { { 1, 1 }, { 0, 1 }, { 0, 0 }, { 1, 0 } };
static const S32 kCornerTile[kCorners][2] = { { 0, 0 }, { -1, 0 }, { -1, -1 }, { 0, -1 } };     // whose texture a corner has

// The textures that SetSpaceCliffTextures gets
enum { kCliffs = 8, kFirstEdge = 8, kCliffTop = 12 };

// Which way the cliff goes, and with it which coordinate chooses its texture
enum CliffKind { kNoCliff, kCliffByX, kCliffByY, kCliffAlongY, kCliffAlongYOther, kCliffAcross, kCliffAcrossOther };

// What the edge looks like by the corners that have ground: 1 bottom left, 2 top left, 4 top right, 8 bottom right
struct SpaceEdge {
    U32 mTexture;                       // from kFirstEdge
    float mCoordinates[kCorners][2];
    CliffKind mCliff;
    float mLine[4];                     // where the cliff is in the tile: from x, y to x, y
};
static const SpaceEdge kSpaceEdges[16] = {
    { 0, { { 1, 0 }, { 0, 0 }, { 0, 1 }, { 1, 1 } }, kNoCliff, { 0, 0, 0, 0 } },
    { 0, { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } }, kCliffAcross, { 0.4f, 0, 0, 0.4f } },
    { 0, { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 0 } }, kCliffAlongY, { 0, 0.6f, 0.4f, 1 } },
    { 1, { { 1, 0 }, { 1, 1 }, { 0, 1 }, { 0, 0 } }, kCliffByY, { 0.4f, 0, 0.4f, 1 } },
    { 0, { { 1, 1 }, { 0, 1 }, { 0, 0 }, { 1, 0 } }, kCliffAlongYOther, { 0.6f, 1, 1, 0.6f } },
    { 3, { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 0 } }, kCliffByY, { 0, 0.4f, 0.4f, 0 } },
    { 1, { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 0 } }, kCliffByX, { 0, 0.5f, 1, 0.6f } },
    { 2, { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 0 } }, kCliffAlongYOther, { 0.4f, 0, 1, 0.6f } },
    { 0, { { 1, 0 }, { 0, 0 }, { 0, 1 }, { 1, 1 } }, kNoCliff, { 0, 0, 0, 0 } },
    { 1, { { 1, 0 }, { 0, 0 }, { 0, 1 }, { 1, 1 } }, kNoCliff, { 0, 0, 0, 0 } },
    { 3, { { 1, 1 }, { 0, 1 }, { 0, 0 }, { 1, 0 } }, kCliffByX, { 0, 0.6f, 0.4f, 1 } },
    { 2, { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } }, kCliffAcrossOther, { 1, 0.4f, 0.4f, 1 } },
    { 1, { { 1, 1 }, { 1, 0 }, { 0, 0 }, { 0, 1 } }, kNoCliff, { 0, 0, 0, 0 } },
    { 2, { { 1, 0 }, { 0, 0 }, { 0, 1 }, { 1, 1 } }, kNoCliff, { 0, 0, 0, 0 } },
    { 2, { { 1, 1 }, { 0, 1 }, { 0, 0 }, { 1, 0 } }, kCliffAlongY, { 0, 0.6f, 0.6f, 0 } },
    { 4, { { 1, 0 }, { 0, 0 }, { 0, 1 }, { 1, 1 } }, kNoCliff, { 0, 0, 0, 0 } },
};

const float kCliffHeight = 8.0f;
const float kCliffRoughness = 0.5f;     // and up to so much less

bool GETerrainMesh::GetIsSpaceTile(U32 x, U32 y) const
{
    return GetIsValidTile(x, y) && (GetWaterInfo(x, y) & kTileSpace) != 0;
}

void GETerrainMesh::SetIsSpace(U32 x, U32 y, bool isSpace)
{
    if (isSpace == GetIsSpaceTile(x, y))
        return;
    SetWaterInfo(x, y, isSpace ? kTileSpace : 0);
    if (isSpace)
        mSpaceTileCount++;
    else
        mSpaceTileCount--;
    for (U32 row = y - 1; row != y + 2; row++) {
        for (U32 column = x - 1; column != x + 2; column++) {
            if (GetIsValidTile(column, row))
                ComputeShorelines(column, row);
        }
    }
}

// The corners of a tile of space that have ground
void GETerrainMesh::ComputeSpaceEdges(U32 x, U32 y)
{
    static const struct {
        S32 mX, mY;
        U32 mCorners;
    } kAround[8] = {
        { -1, 1, kShoreTopLeft }, { 1, 1, kShoreTopRight }, { -1, -1, kShoreBottomLeft }, { 1, -1, kShoreBottomRight },
        { 0, 1, kShoreTopLeft | kShoreTopRight }, { 1, 0, kShoreTopRight | kShoreBottomRight },
        { 0, -1, kShoreBottomLeft | kShoreBottomRight }, { -1, 0, kShoreBottomLeft | kShoreTopLeft },
    };
    U32 info = kTileSpace;
    for (U32 i = 0; i < 8; i++) {
        if (GetIsValidTile(x + kAround[i].mX, y + kAround[i].mY) && !GetIsSpaceTile(x + kAround[i].mX, y + kAround[i].mY))
            info |= kAround[i].mCorners;
    }
    SetWaterInfo(x, y, (unsigned char)info);
}

void GETerrainMesh::SetSpaceCliffTextures(const std::vector<GETexture *> &textures)
{
    mSpaceCliffTextures = textures;
}

U32 GETerrainMesh::GetMaterialOf(GETexture *texture)
{
    std::map<GETexture *, U32 BY_TEXTURE>::iterator found = mTerrainMaterialMap.find(texture);
    if (found != mTerrainMaterialMap.end())
        return (*found).second;
    U32 material = mTerrainMaterials.size();
    GETMMaterial added;
    added.mTexture = texture;
    mTerrainMaterialMap.insert(std::pair<GETexture *const, U32>(texture, material));
    mTerrainMaterials.push_back(added);
    texture->Reference();
    return material;
}

// A tile's two triangles, or one at the map's edge; its corners in the order above
void GETerrainMesh::AddTilePolygons(U32 x, U32 y, const GETextureCoordinate *coordinates, const float *opacities, U32 material,
                                    GETMPolygon *&polygon)
{
    static const U32 kTriangles[4][3] = { { 2, 1, 3 }, { 1, 0, 3 }, { 2, 1, 0 }, { 2, 0, 3 } };
    bool isDrawn[4];
    isDrawn[0] = GetIsRightEdgeTile(x, y);
    isDrawn[1] = !isDrawn[0] && GetIsLeftEdgeTile(x, y);
    isDrawn[2] = !isDrawn[0] && !isDrawn[1] && !GetIsTopEdgeTile(x, y);
    isDrawn[3] = !isDrawn[0] && !isDrawn[1] && !GetIsBottomEdgeTile(x, y);
    for (U32 i = 0; i < 4; i++) {
        if (!isDrawn[i])
            continue;
        for (U32 j = 0; j < 3; j++) {
            U32 corner = kTriangles[i][j];
            polygon->mVertices[j] = &mTerrainVertices[x - mVisibleLeft + kCornerAt[corner][0]][y - mVisibleBottom + kCornerAt[corner][1]];
            polygon->mCoordinates[j] = coordinates[corner];
            polygon->mOpacity[j] = opacities[corner];
        }
        mTerrainMaterials[material].mPolygons.push_back(polygon);
        polygon++;
        mVisiblePolyCount++;
    }
}

// A point of a cliff. It is seen as much as the ground that it hangs from
GETerrainMesh::GETMRenderVertex *GETerrainMesh::AddCliffVertex(float x, float y, float z, const GETMRenderVertex *ground)
{
    mEdgeWorldPoints.push_back(GE3DPoint(x, y, z));
    GETMRenderVertex *vertex = new GETMRenderVertex;
    vertex->mVisibility = 1.0f;
    vertex->mClipFlags = 0x3f;
    vertex->mSeenAs = ground;
    mEdgeRenderVertices.push_back(vertex);
    return vertex;
}

void GETerrainMesh::AddCliffPolygons(U32 x, U32 y, const float *line, GETexture *texture, GETMPolygon *&polygon)
{
    if ((S32)(x + y) == mLeftEdge || (S32)(x + y) == mRightEdge)
        return;
    GETMRenderVertex *top[2];
    GETMRenderVertex *bottom[2];
    for (U32 i = 0; i < 2; i++) {
        float atX = x + line[2 * i];
        float atY = y + line[2 * i + 1];
        U32 pointX = UMFloor(atX + 0.5f);       // the corner it is at, which is the ground's
        U32 pointY = UMFloor(atY + 0.5f);
        const GETMRenderVertex *ground = &mTerrainVertices[pointX - mVisibleLeft][pointY - mVisibleBottom];
        float z = GetIsValidPoint(pointX, pointY) ? GetZ(pointX, pointY) - 0.02f : 0.0f;
        top[i] = AddCliffVertex(atX, atY, z, ground);
        bottom[i] = AddCliffVertex(atX, atY, z - kCliffHeight + mFractal->GetValue(pointX & 15, pointY & 15) * kCliffRoughness, ground);
    }
    GETMRenderVertex *const corners[2][3] = { { top[0], top[1], bottom[0] }, { bottom[0], top[1], bottom[1] } };
    static const float kCoordinates[2][3][2] = { { { 0, 0 }, { 1, 0 }, { 0, 1 } }, { { 0, 1 }, { 1, 0 }, { 1, 1 } } };
    U32 material = GetMaterialOf(texture);
    for (U32 triangle = 0; triangle < 2; triangle++) {
        for (U32 j = 0; j < 3; j++) {
            polygon->mVertices[j] = corners[triangle][j];
            polygon->mCoordinates[j] = GETextureCoordinate(kCoordinates[triangle][j][0], kCoordinates[triangle][j][1]);
            polygon->mOpacity[j] = 1.0f;
        }
        mTerrainMaterials[material].mPolygons.push_back(polygon);
        polygon++;
        mVisiblePolyCount++;
    }
}

void GETerrainMesh::AddSpaceTile(U32 x, U32 y, GETMPolygon *&polygon)
{
    static const float kHides[kCorners] = { kHidesUnseen, kHidesUnseen, kHidesUnseen, kHidesUnseen };
    static const float kOpaque[kCorners] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GETextureCoordinate coordinates[kCorners];
    AddTilePolygons(x, y, coordinates, kHides, 0, polygon);
    U32 corners = GetWaterInfo(x, y) >> 1 & 15;
    if (corners == 0 || mSpaceCliffTextures.size() <= kCliffTop)
        return;
    const SpaceEdge &edge = kSpaceEdges[corners];
    for (U32 i = 0; i < kCorners; i++)
        coordinates[i] = GETextureCoordinate(edge.mCoordinates[i][0], edge.mCoordinates[i][1]);
    AddTilePolygons(x, y, coordinates, kOpaque, GetMaterialOf(mSpaceCliffTextures[kFirstEdge + edge.mTexture]), polygon);
    U32 image = 0;
    switch (edge.mCliff) {
    case kNoCliff:
        return;
    case kCliffByX:
        image = x;
        break;
    case kCliffByY:
        image = y;
        break;
    case kCliffAlongY:
        image = x * 2;
        break;
    case kCliffAlongYOther:
        image = x * 2 + 1;
        break;
    case kCliffAcross:
        image = y * 2;
        break;
    case kCliffAcrossOther:
        image = y * 2 + 1;
        break;
    }
    AddCliffPolygons(x, y, edge.mLine, mSpaceCliffTextures[image % kCliffs], polygon);
}

// Space, or ground that touches it: that has rock at the corners there. Any other tile is for the caller
bool GETerrainMesh::AddBySpace(U32 x, U32 y, GETMPolygon *&polygon)
{
    if (GetIsSpaceTile(x, y)) {
        AddSpaceTile(x, y, polygon);
        return true;
    }
    if (mSpaceCliffTextures.size() <= kCliffTop)
        return false;
    GETexture *textures[kCorners];
    GETextureSet *sets[kCorners];
    bool isTouching = false;
    for (U32 i = 0; i < kCorners; i++) {
        U32 tileX = x + kCornerTile[i][0];
        U32 tileY = y + kCornerTile[i][1];
        sets[i] = GetIsValidTile(tileX, tileY) ? mTextureSets[GetTextureSetID(tileX, tileY)] : mTextureSets[GetTextureSetID(x, y)];
        textures[i] = NULL;
        // the four tiles around the corner
        U32 right = x + kCornerAt[i][0];
        U32 top = y + kCornerAt[i][1];
        if (GetIsSpaceTile(right, top) || GetIsSpaceTile(right - 1, top) || GetIsSpaceTile(right - 1, top - 1) || GetIsSpaceTile(right, top - 1)) {
            textures[i] = mSpaceCliffTextures[kCliffTop];
            isTouching = true;
        }
    }
    if (!isTouching)
        return false;
    for (U32 i = 0; i < kCorners; i++) {
        if (textures[i] == NULL)
            textures[i] = sets[i]->GetTexture(x, y);
        else
            sets[i] = NULL;
    }
    // the first of them is all over the tile, the others fade in over it, each at its corners
    bool isBase = true;
    GETexture *last = NULL;
    while (true) {
        S32 next = -1;
        for (U32 i = 0; i < kCorners; i++) {
            if ((isBase || GEIsTextureBefore(last, textures[i])) && (next < 0 || GEIsTextureBefore(textures[i], textures[next])))
                next = i;
        }
        if (next < 0)
            break;
        last = textures[next];
        GETextureCoordinate coordinates[kCorners];
        float opacities[kCorners];
        for (U32 i = 0; i < kCorners; i++) {
            opacities[i] = isBase || textures[i] == last ? 1.0f : 0.0f;
            if (sets[next] != NULL)
                sets[next]->GetTextureCoordinate(x + kCornerAt[i][0], y + kCornerAt[i][1], coordinates[i]);
            else
                coordinates[i] = GETextureCoordinate((float)kCornerAt[i][0], 1.0f - kCornerAt[i][1]);
        }
        if (sets[next] != NULL) {               // the end of an image, where the next begins
            if (coordinates[1].GetV() == 0.0f) {
                coordinates[1].SetV(1.0f);
                coordinates[0].SetV(1.0f);
            }
            if (coordinates[3].GetU() == 0.0f) {
                coordinates[3].SetU(1.0f);
                coordinates[0].SetU(1.0f);
            }
        }
        AddTilePolygons(x, y, coordinates, opacities, GetMaterialOf(last), polygon);
        isBase = false;
    }
    return true;
}
