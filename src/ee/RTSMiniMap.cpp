// RTSMiniMap: the engine's part of the small map (docs/MAP.md).
#include "RTSMiniMap.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/GEScreen.h"
#include "../lle/GESurface.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/TSScheduler.h"

#include <string.h>

#define SOURCE "C:\\sssi development\\RTS Engine\\Map\\RTSMiniMap.cpp"

RTSMiniMap::RTSMiniMap(EEPlayer *player, GEScreen *screen)
{
    GESurfaceDescription description;
    GESurface *surface = NULL;
    S32 theResult;

    mPlayer = player;
    mTerrainTexture = NULL;
    mWorldTexture = NULL;
    mWorldSurface = NULL;

    description.mType = kSurfaceTexture;
    description.mPixelFormat = kPixelFormatR5G6B5;
    description.mWidth = kMiniMapTerrainSize;
    description.mHeight = kMiniMapTerrainSize;
    description.mPixelDepth = 16;
    description.mVolatility = 1;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    theResult = screen->CreateSurface(description, &surface);
    ES_VERIFY_AT(SOURCE, 61, theResult == keseOK);
    this->mTerrainTexture = screen->GetTextureManager()->MakeTexture(surface);
    ES_VERIFY_AT(SOURCE, 65, this->mTerrainTexture != NULL);
    mTerrainTexture->Reference();
    mTerrainTexture->SetStageMinFilterMode(1, kAllStages);
    mTerrainTexture->SetStageMagFilterMode(1, kAllStages);
    mTerrainTexture->SetStageMipFilterMode(0, kAllStages);
    mTerrainTexture->SetStageTextureAddressingMode(0, kAllStages);
    surface->Dereference();

    description.mType = kSurfaceTexture;
    description.mPixelFormat = kPixelFormatA4R4G4B4;
    description.mWidth = kMiniMapWorldSize;
    description.mHeight = kMiniMapWorldSize;
    description.mVolatility = 0;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    theResult = screen->CreateSurface(description, &surface);
    ES_VERIFY_AT(SOURCE, 91, theResult == keseOK);
    surface->Clear(GEColor(0.0f, 0.0f, 0.0f), 1.0f);
    this->mWorldTexture = screen->GetTextureManager()->MakeTexture(surface);
    ES_VERIFY_AT(SOURCE, 98, this->mWorldTexture != NULL);
    mWorldTexture->Reference();
    mWorldTexture->SetStageMinFilterMode(0, kAllStages);
    mWorldTexture->SetStageMagFilterMode(0, kAllStages);
    mWorldTexture->SetStageMipFilterMode(0, kAllStages);
    mWorldTexture->SetStageTextureAddressingMode(0, kAllStages);
    surface->Dereference();

    description.mType = kSurfacePlain;
    description.mPixelFormat = kPixelFormatA4R4G4B4;
    description.mWidth = kMiniMapWorldSize;
    description.mHeight = kMiniMapWorldSize;
    description.mVolatility = 0;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    theResult = screen->CreateSurface(description, &mWorldSurface);
    ES_VERIFY_AT(SOURCE, 124, theResult == keseOK);
    mWorldSurface->Clear(GEColor(0.0f, 0.0f, 0.0f), 1.0f);

    ES_VERIFY_AT(SOURCE, 131, TSScheduler::CreateCriticalSection(this->mTerrainCriticalSection) == keseOK);
    ES_VERIFY_AT(SOURCE, 132, TSScheduler::CreateCriticalSection(this->mUnitCriticalSection) == keseOK);
    mBattleWidth = kMiniMapWorldSize;
    mBattleHeight = kMiniMapWorldSize;
    this->mBattleFlags = new unsigned char[kMiniMapWorldSize * kMiniMapWorldSize];
    ES_VERIFY_AT(SOURCE, 138, this->mBattleFlags != NULL);
    memset(mBattleFlags, 0, kMiniMapWorldSize * kMiniMapWorldSize);
}

RTSMiniMap::~RTSMiniMap()
{
    TSScheduler::DestroyCriticalSection(mTerrainCriticalSection);
    TSScheduler::DestroyCriticalSection(mUnitCriticalSection);
    mTerrainTexture->Dereference();
    mWorldTexture->Dereference();
    mWorldSurface->Dereference();
    if (mBattleFlags != NULL)
        delete[] mBattleFlags;
}

void RTSMiniMap::FUN_00519bc1(const GE2DPoint &where)
{
    GE2DPoint tile(where.GetX() + 0.5f, where.GetY() + 0.5f);
    GE2DPoint pixel;
    RTSMiniMapBattle battle;
    mTileToWorld.Apply(tile, pixel);
    battle.mX = (unsigned char)pixel.GetX();
    battle.mY = (unsigned char)pixel.GetY();
    if (mBattleFlags[battle.mY * mBattleWidth + battle.mX] == 0)
        mBattles.push_back(battle);
    mBattleFlags[battle.mY * mBattleWidth + battle.mX] = 8;
}
