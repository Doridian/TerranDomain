#include "EEE3DStorm.h"

#include "../lle/FSFile.h"
#include "../lle/GEModel.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEUnit.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

EEE3DStorm::EEE3DStorm(U32 kind, const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect) : EEEffect3D(NULL, effect, kind, false)
{
    mTiles = tiles;
    mAge = 0.0f;
    mUnknown74 = 0;
    mDensity = 0.0f;
    mModel = NULL;
    mDuration = 5000;
    mIsLoaded = false;
    mAmount = 1.0f;
    mStays = false;
    mSpeed = 0.0f;
    mHeight = 0.0f;
    FUN_004f18d1();
}

EEE3DStorm::EEE3DStorm(U32 kind) : EEEffect3D(kind)
{
    mAge = 0.0f;
    mDensity = 0.0f;
    mUnknown74 = 0;
    mModel = NULL;
    mAmount = 1.0f;
    mIsLoaded = false;
    mStays = false;
    mSpeed = 0.0f;
    mDuration = 5000;
    mHeight = 0.0f;
}

EEE3DStorm::~EEE3DStorm()
{
    if (mModel != NULL) {
        mModel->Dereference();
        mModel = NULL;
    }
}

void EEE3DStorm::FUN_004f1623(const U2DPoint<S32> &to, U2DRectangle<S32> &area)
{
    GETransformation transformation;
    U2DPoint<S32> tile;
    S32 sumX = 0;
    S32 sumY = 0;

    if (mTiles.size() > 0) {
        area.SetTopLeft(mCenter);
        area.SetBottomRight(mCenter);
        for (S32 i = mTiles.size() - 1; i >= 0; i--) {
            U2DPoint<S32> offset;

            offset.SetXY(mTiles[i].GetX() - mCenter.GetX(), mTiles[i].GetY() - mCenter.GetY());
            tile = to;
            tile.X() += offset.GetX();
            tile.Y() += offset.GetY();

            const U2DPoint<S32> &from = mTiles[i];
            S32 direction = FUN_0062f451(from.GetX(), from.GetY(), tile.GetX(), tile.GetY());

            FUN_00632f42(mTiles[i], tile, direction, 1);
            if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile) != NULL)
                mTiles[i] = tile;
            sumX += mTiles[i].GetX();
            sumY += mTiles[i].GetY();
            area.Extend(mTiles[i]);
        }
        S32 y = sumY / mTiles.size();
        S32 x = sumX / mTiles.size();

        mCenter.SetXY(x, y);
        transformation.SetX((float)mCenter.GetX());
        transformation.SetY((float)mCenter.GetY());
        transformation.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetZ(mCenter.GetX(), mCenter.GetY()));
        SetTransformation(transformation);

        S32 width = area.GetWidth() / 2;
        S32 height = area.GetHeight() / 2;

        mRadius = (float)(width > height ? width : height);
    }
}

const U2DPoint<S32> &EEE3DStorm::FUN_004f18d1()
{
    GETransformation transformation;
    U2DRectangle<S32> area;
    S32 sumX = 0;
    S32 sumY = 0;

    if (mTiles.size() > 0) {
        area.SetBottomRight(mTiles.back());
        area.SetTopLeft(mTiles.back());
        for (S32 i = mTiles.size() - 2; i >= 0; i--)
            area.Extend(mTiles[i]);
    }
    if (mTiles.size() > 0) {
        for (S32 i = mTiles.size() - 1; i >= 0; i--) {
            sumX += mTiles[i].GetX();
            sumY += mTiles[i].GetY();
        }
        S32 y = sumY / mTiles.size();
        S32 x = sumX / mTiles.size();

        mCenter.SetXY(x, y);
        transformation.SetX((float)mCenter.GetX());
        transformation.SetY((float)mCenter.GetY());
        transformation.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetZ(mCenter.GetX(), mCenter.GetY()));
        SetTransformation(transformation);
    }
    return mCenter;
}

void EEE3DStorm::FUN_004f1a85(U2DRectangle<S32> &area)
{
    if (mTiles.size() > 0) {
        area.SetBottomRight(mTiles.back());
        area.SetTopLeft(mTiles.back());
        for (S32 i = mTiles.size() - 2; i >= 0; i--)
            area.Extend(mTiles[i]);
    }
}

void EEE3DStorm::FUN_004f1aff()
{
    EEGraphicEffect *effect = mEffect;

    mSpeed = effect->GetField_ac();
    mHeight = effect->GetField_b0();
    mDensity = effect->GetField_b4();
    mDuration = effect->GetField_8c();
}

S32 EEE3DStorm::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    U32 count = 0;
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    if (result == keseOK) {
        result = file->Read(mAge);
        if (result == keseOK) {
            result = file->Read(count);
            if (result == keseOK) {
                for (U32 i = 0; i < count && result == keseOK; i++) {
                    S32 x;
                    S32 y;

                    result = file->Read(x);
                    if (result == keseOK) {
                        result = file->Read(y);
                        if (result == keseOK) {
                            U2DPoint<S32> tile;

                            tile.SetXY(x, y);
                            mTiles.push_back(tile);
                        }
                    }
                }
                if (result == keseOK) {
                    result = mCenter.Load(*file);
                    if (result == keseOK) {
                        result = file->Read(mAmount);
                        if (result == keseOK)
                            result = file->Read(mStays);
                    }
                }
            }
        }
    }
    return result;
}

S32 EEE3DStorm::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(minor, major, file);

    if (result == keseOK) {
        result = file->Write(mAge);
        if (result == keseOK) {
            result = file->Write((U32)mTiles.size());
            if (result == keseOK) {
                for (std::vector<U2DPoint<S32> >::iterator i = mTiles.begin(); i != mTiles.end() && result == keseOK; ++i) {
                    result = file->Write((*i).GetX());
                    if (result == keseOK)
                        result = file->Write((*i).GetY());
                }
                if (result == keseOK) {
                    result = mCenter.Save(*file);
                    if (result == keseOK) {
                        result = file->Write(mAmount);
                        if (result == keseOK)
                            result = file->Write(mStays);
                    }
                }
            }
        }
    }
    return result;
}
