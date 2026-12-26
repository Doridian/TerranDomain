// What a unit's graphics find in its models: the points that something is
// attached to, and the materials in the player's colour.
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#define protected public
#include "../../src/lle/GEMaterial.h"
#include "../../src/lle/GEModel.h"
#include "../../src/ee/EEGraphicObject.h"
#undef private
#undef protected

const S32 kTreeModels = 6;
const S32 kTreePoints = 4;                          // of a model
const S32 kTreeFrames = 3;

static GEModel *sTree[kTreeModels];
static GEModel *sChildren[kTreeModels][kTreeModels];
static Made<GEMaterial> sTreeMaterials[kTreeModels][kTreePoints];
static GEMaterial *sTreeMaterialPointers[kTreeModels][kTreePoints];
static GE3DPoint sTreePoints[kTreeModels][kTreeFrames][kTreePoints];
static GE3DPoint *sTreeFrames[kTreeModels][kTreeFrames];
static GEBoundingBox sTreeBoxes[kTreeModels];
static GETransformation sTreeTransforms[kTreeModels];
static UString *sTreeNames[kTreeModels];

static S32 TreeNumber(const GEModel *model)
{
    S32 i;
    for (i = 0; i < kTreeModels && sTree[i] != model; i++)
        ;
    return i;
}

static void PutPoints(Test &t, const ModelPoints_00570597 *points)
{
    t.Put(points == NULL);
    if (points == NULL)
        return;
    t.Put(points->GetCount());
    for (U32 i = 0; i < points->GetCount(); i++) {
        t.Put(TreeNumber(points->mPoints[i]->mModel));
        t.Put(points->mPoints[i]->mPoint);
    }
}

static GE3DPoint TreePoint(Test &t)
{
    return GE3DPoint(t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f));
}

static void MakeTree(Test &t)
{
    static const char *const kPointNames[] = {
        "damage_trail", "weapon_mount", "weapon_mount2", "attack", "status bar", "status", "impact", "light", "other", "",
        "damage_trail_2", "exhaust_trail"
    };
    S32 i;
    S32 j;

    for (i = 0; i < kTreeModels; i++) {
        GEModel *model = sTree[i];

        model->mSubModelCount = 0;
        model->mParentModel = NULL;
        if (i > 0) {
            GEModel *parent = sTree[t.Random(0, i - 1)];

            model->mParentModel = parent;
            parent->mSubModels[parent->mSubModelCount++] = model;
        }
        model->mReferenceCount = 0;
        model->mTagPointCount = t.OneIn(4) ? 0 : t.Random(1, kTreePoints);
        model->mMaterialCount = t.Random(0, kTreePoints);
        model->mFrameCount = t.Random(1, kTreeFrames);
        for (j = 0; j < 3; j++) {
            for (S32 k = 0; k < 4; k++)
                sTreeTransforms[i].mElements[j][k] = t.RandomFloat(-3.0f, 3.0f);
        }
        sTreeBoxes[i].mTopRightBack = TreePoint(t);
        for (j = 0; j < kTreePoints; j++) {
            sTreeNames[i][j] = kPointNames[t.Random() % (sizeof(kPointNames) / sizeof(kPointNames[0]))];
            sTreeMaterials[i][j]->mName = t.OneIn(2) ? "player color" : t.OneIn(2) ? "player" : "wood";
            for (S32 k = 0; k < kTreeFrames; k++)
                sTreePoints[i][k][j] = TreePoint(t);
        }
    }
}

DIFFTEST(TagPoints, "EEGraphicObject::FUN_004d2f81")
{
    typedef std::map<U32, EEGraphicObject::ModelPointsMap *> TrailMap;
    void (EEGraphicObject::*find)(U32, GEModel *, const GETransformation &);
    static Made<GEModel> models[kTreeModels];
    static Made<EEGraphicObject> object;
    S32 i;
    S32 j;

    t.Function(find);
    for (i = 0; i < kTreeModels; i++) {
        sTree[i] = models[i];
        sTreeNames[i] = new UString[kTreePoints];
        sTree[i]->mSubModels = sChildren[i];
        sTree[i]->mMaterials = sTreeMaterialPointers[i];
        sTree[i]->mTagPoints = sTreeFrames[i];
        sTree[i]->mTagPointNames = sTreeNames[i];
        sTree[i]->mBoundingBoxes = &sTreeBoxes[i];
        sTree[i]->mInternalTransforms = &sTreeTransforms[i];
        for (j = 0; j < kTreePoints; j++) {
            new (&sTreeMaterials[i][j]->mName) UString;
            sTreeMaterialPointers[i][j] = sTreeMaterials[i][j];
        }
        for (j = 0; j < kTreeFrames; j++)
            sTreeFrames[i][j] = sTreePoints[i][j];
    }
    while (t.Case(5000)) {
        GETransformation parent;
        U32 animation = t.OneIn(3) ? 0 : t.Random(0, kAnimationCount - 1);

        MakeTree(t);
        object.Clear();
        new (&object->mDamageTrails) TrailMap;
        object->mModels[0] = t.OneIn(2) ? sTree[0] : NULL;
        object->mLastFrames[5] = t.Random(0, kTreeFrames - 1);
        object->mStatusBarPoint = TreePoint(t);
        for (j = 0; j < 4; j++)
            parent.mElements[j % 3][j] = t.RandomFloat(-3.0f, 3.0f);
        // again: what's there is added to
        for (S32 times = t.Random(1, 2); times > 0; times--)
            (object->*find)(animation, sTree[t.OneIn(4) ? 1 : 0], parent);
        t.Put(&object->mAttackPoint, 3 * sizeof(GE3DPoint));
        t.Put((U32)object->mDamageTrails.size());
        for (TrailMap::iterator trail = object->mDamageTrails.begin(); trail != object->mDamageTrails.end(); ++trail) {
            t.Put((*trail).first);
            t.Put((U32)(*trail).second->size());
            EEGraphicObject::ModelPointsMap::iterator points = (*trail).second->begin();
            t.Put(TreeNumber((*points).first));
            PutPoints(t, (*points).second);
        }
        for (i = 0; i < kAnimationCount; i++) {
            PutPoints(t, object->mWeaponMounts[i]);
            t.Put((U32)object->mPlayerColors[i].size());
            for (j = 0; j < (S32)object->mPlayerColors[i].size(); j++) {
                PlayerColorMaterials_004d38ef *colors = object->mPlayerColors[i][j];

                t.Put(TreeNumber(colors->mModel));
                t.Put((U32)colors->mMaterials.size());
                for (U32 k = 0; k < colors->mMaterials.size(); k++)
                    t.Put(colors->mMaterials[k]);
            }
        }
    }
}
