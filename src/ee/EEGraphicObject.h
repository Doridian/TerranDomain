// EEGraphicObject: what a unit or an effect looks like, db\dbgraphics.dat. Its
// models, textures and sounds are there while something references it.
#ifndef EE_EEGRAPHICOBJECT_H
#define EE_EEGRAPHICOBJECT_H

#include "../common/StaticAssert.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GETransformation.h"
#include "../lle/UString.h"
#include "EEDatabase.h"
#include "ModelPoints.h"

#include <map>
#include <vector>

class EEEvent;
class EEOrbital;
class EESoundObject;
class EEWheel;
class FSFileSpec;
class GEColor;
class GEModel;
class GETexture;
struct DbGraphicRow;
struct GETextureDescription;

const U32 kAnimationCount = 14;

// A turret of the model: where it's mounted.
struct Turret_004d3cca {
    Turret_004d3cca(const GE3DPoint &point, const GETransformation &transformation, GEModel *model)
    {
        mPoint = point;
        mTransformation = transformation;
        mModel = model;
    }
    GEModel *GetModel() const { return mModel; }                    // (our name)

    GE3DPoint mPoint;
    GETransformation mTransformation;
    GEModel *mModel;
};

ASSERT_SIZE(Turret_004d3cca, 0x50);

// The materials of a model that show the player's color.
struct PlayerColorMaterials_004d38ef {
    PlayerColorMaterials_004d38ef(GEModel *model) { mModel = model; }

    GEModel *mModel;
    std::vector<U32> mMaterials;
};

ASSERT_SIZE(PlayerColorMaterials_004d38ef, 0x14);

class EEGraphicObject {
public:
    struct ModelPointsMap : public std::map<GEModel *, ModelPoints_00570597 *> { ModelPointsMap(); };

    EEGraphicObject();
    virtual ~EEGraphicObject();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static void FUN_004d1f02(FSFileSpec &file);     // writes which are loaded
    static void FUN_004d1f6a(EEGraphicObject *graphic, DbGraphicRow *row);     // takes the row's fields
    static U32 FUN_004d1708() { return DAT_008d1d68.size(); }
    static EEGraphicObject *FUN_00406a4f(U32 index)
    {
        return index < DAT_008d1d68.size() ? DAT_008d1d68[index] : NULL;
    }

    GEModel *GetModel(U32 index) const { return mModels[index]; }
    const EEOrbital *GetOrbital(U32 index) const { return mOrbitals[index]; }
    const EEWheel *GetWheel(U32 index) const { return mWheels[index]; }
    U32 FUN_0040dd91() const;                    // how many turrets it has
    U32 GetTurretCount() const { return mTurrets.size(); }          // these two are our names
    Turret_004d3cca *GetTurret(U32 index) { return mTurrets[index]; }
    GEModel *FUN_0062636d(U32 index) const;       // a turret's model
    const GETransformation &FUN_0062637f(U32 index) const;     // and how it stands on its unit
    U32 FUN_00575324() const { return mOrbitals.size(); }
    U32 FUN_005f3421() const { return mWheels.size(); }
    EESoundObject *GetSound(U32 animation) const { return mSounds[animation]; }
    EESoundObject *GetOtherSound(U32 animation) const { return mOtherSounds[animation]; }
    ModelPoints_00570597 *FUN_004d291f(U32 animation, U32 trail);  // where the trail of damage starts; NULL without
    S32 FUN_004d2979(GEModel *model, U32 &index);   // a turret's index: keseOK, or 3 without
    S32 FUN_004d29bc();                             // references it: the first loads it
    void FUN_004d33c5(const GEColor &color, U32 animation);     // gives the model a player's color
    S32 FUN_004d343b();                             // drops a reference: the last unloads it

    std::vector<Turret_004d3cca *> mTurrets;
    std::vector<EEOrbital *> mOrbitals;
    std::vector<EEWheel *> mWheels;
    std::vector<PlayerColorMaterials_004d38ef *> mPlayerColors[kAnimationCount];
    ModelPoints_00570597 *mWeaponMounts[kAnimationCount];
    std::map<U32, ModelPointsMap *> mDamageTrails;
    GE3DPoint mAttackPoint;                         // at the first frame of animation 5
    GE3DPoint mLastAttackPoint;                     // and at its last
    GE3DPoint mStatusBarPoint;
    UString *mModelFile;
    UString *mTextureFile;
    UString *mOtherModelFile;
    UString *mOtherTextureFile;
    UString *mModelFiles[kAnimationCount];          // those animations with one of their own
    UString *mTextureFiles[kAnimationCount];
    GETexture *mTextures[kAnimationCount];
    GEModel *mModels[kAnimationCount];
    GEModel *mModel;
    GETexture *mTexture;
    GEModel *mOtherModel;                           // for its shadow; NULL without one of its own
    GETexture *mOtherTexture;                       // of its shadow
    EESoundObject *mSounds[kAnimationCount];
    EESoundObject *mOtherSounds[kAnimationCount];
    S32 mField_29c;
    S32 mUnknown2f0;                                // never set here
    S32 mField_2ac;
    float mField_2bc;
    float mField_2b4;
    float mField_2a0;                               // a hundredth of the table's
    S32 mIndex;
    S32 mField_70;
    S32 mField_74;
    S32 mField_2a4;
    S32 mField_2c0;
    S32 mField_8c[kAnimationCount];
    S32 mFirstFrames[kAnimationCount];
    S32 mLastFrames[kAnimationCount];
    S32 mField_84[kAnimationCount];
    S32 mField_90[kAnimationCount];                 // of mSounds; -1 without
    S32 mField_94[kAnimationCount];                 // of mOtherSounds
    S32 mFrameCounts[kAnimationCount];
    S32 mField_298;
    S32 mField_28c;
    U32 mReferenceCount;
    U32 mField_2c4;
    bool mField_a0[kAnimationCount];
    bool mField_290;
    bool mField_6c;
    bool mField_2b0;
    bool mField_88[kAnimationCount];
    bool mField_78[kAnimationCount];
    bool mField_2c8;
    volatile bool mIsLoading;                       // another thread is at it

private:
    void FUN_004d1ad4(GEModel *model, const GETransformation &parent);  // finds its turrets, orbitals and wheels
    // loads a texture; the last isn't used
    void FUN_004d2ed8(const UString &file, GETexture *&texture, const GETextureDescription &description, U32);
    void FUN_004d2f81(U32 animation, GEModel *model, const GETransformation &parent);   // finds points and materials

    static std::vector<EEGraphicObject *> DAT_008d1d68;
    // four that nothing makes any more; EEEvent::FUN_005b9fe0 still deletes them
    friend class EEEvent;
    static EEGraphicObject *DAT_008d1d54;
    static EEGraphicObject *DAT_008d1d58;
    static EEGraphicObject *DAT_008d1d5c;
    static EEGraphicObject *DAT_008d1d60;
};

ASSERT_SIZE(EEGraphicObject, 0x4e0);

#endif
