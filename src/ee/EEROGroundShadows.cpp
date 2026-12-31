#include "EEROGroundShadows.h"

#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEGraphicObject.h"
#ifdef PORT
#include "EEROUnits.h"
#endif
#include "EEUnitClass.h"
#include "EmpireEarth.h"

// how far a shadow is above the ground, and how much smaller it is with each
// unit of height
const float kShadowHeight = 0.01f;
const float kShadowShrinking = 0.1f;

GEModel *EEROGroundShadows::DAT_009128fc;

EEROGroundShadows::EEROGroundShadows()
{
}

EEROGroundShadows::~EEROGroundShadows()
{
}

void EEROGroundShadows::FUN_00506fb9()
{
    FUN_0050130d();
    FUN_00503b83();
}

void EEROGroundShadows::FUN_005067d4()
{
}

void EEROGroundShadows::FUN_00506851()
{
    GETextureCoordinate topLeft(0.0f, 0.0f);
    GETextureCoordinate topRight(1.0f, 0.0f);
    GETextureCoordinate bottomLeft(0.0f, 1.0f);
    GETextureCoordinate bottomRight(1.0f, 1.0f);

    {
        UString name("StaticShadow");

        DAT_009128fc = gModelManager->CreateModel(2, 4, 1, 0, 1, 0, name, kVertexArrayColored);
    }
    DAT_009128fc->Reference();
    DAT_009128fc->GetVertexArray(0)->SetPoint(GE3DPoint(-0.5f, 0.5f, 0.0f), 0);
    DAT_009128fc->GetVertexArray(0)->SetPoint(GE3DPoint(0.5f, 0.5f, 0.0f), 1);
    DAT_009128fc->GetVertexArray(0)->SetPoint(GE3DPoint(-0.5f, -0.5f, 0.0f), 2);
    DAT_009128fc->GetVertexArray(0)->SetPoint(GE3DPoint(0.5f, -0.5f, 0.0f), 3);
    DAT_009128fc->GetVertexArray(0)->SetTextureCoordinate(topLeft, 0);
    DAT_009128fc->GetVertexArray(0)->SetTextureCoordinate(topRight, 1);
    DAT_009128fc->GetVertexArray(0)->SetTextureCoordinate(bottomLeft, 2);
    DAT_009128fc->GetVertexArray(0)->SetTextureCoordinate(bottomRight, 3);
    DAT_009128fc->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    DAT_009128fc->GetPolygonArray(0)->SetVertexIndex2(0, 3);
    DAT_009128fc->GetPolygonArray(0)->SetVertexIndex3(0, 1);
    DAT_009128fc->GetPolygonArray(0)->SetVertexIndex1(1, 0);
    DAT_009128fc->GetPolygonArray(0)->SetVertexIndex2(1, 2);
    DAT_009128fc->GetPolygonArray(0)->SetVertexIndex3(1, 3);
    DAT_009128fc->GetMaterial(0)->SetColor(GEColor(1.0f, 1.0f, 1.0f));
    DAT_009128fc->GetMaterial(0)->SetOpacity(1.0f);
    DAT_009128fc->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    DAT_009128fc->GetMaterial(0)->SetPolygonRangeLength(2, 0);
    DAT_009128fc->GetMaterial(0)->SetVertexStartingIndex(0);
    DAT_009128fc->GetMaterial(0)->SetVertexRangeLength(4);
    DAT_009128fc->ComputeModelNormals();
    DAT_009128fc->ComputeBoundingVolumes();
}

void EEROGroundShadows::FUN_00508390()
{
    EEEffect::List::iterator list;
    std::deque<EEEffect *>::iterator effect;
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    FUN_0050496b();
    FUN_005047b2();

    float alphaTestingRefValue = DAT_00919794->GetAlphaTestingRefValue(DAT_00918ea8.mValues.mScreenID);

    DAT_00919794->SetAlphaTestingRefValue(0.0f, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetShadingColorSource(0, screen);
    DAT_00919794->SetCulling(kCullNone);
#ifdef PORT
    if (DAT_00918ea8.mValues.mDisplayShadows && !EEROUnits::HasShadows()) {
#else
    if (DAT_00918ea8.mValues.mDisplayShadows) {
#endif
        FUN_00506c21(DAT_008d2cb8.mSimpleShadows);
        FUN_00506d14(DAT_008d2cb8.mUnitShadows);
    }
    for (list = DAT_008d2c78[kEffectsWithShadows].begin(); list != DAT_008d2c78[kEffectsWithShadows].end(); ++list) {
        EEEffect::FUN_004f842f((*list).first);
        for (effect = (*list).second.begin(); effect != (*list).second.end(); ++effect)
            (*effect)->Slot08();
        EEEffect::FUN_004f9716();
        EEEffect::FUN_004f8c2b();
    }
    DAT_00919794->SetAlphaTestingRefValue(alphaTestingRefValue, DAT_00918ea8.mValues.mScreenID);
}

void EEROGroundShadows::FUN_0050dc3a()
{
}

void EEROGroundShadows::FUN_00506c21(RenderLists::SimpleMap &objects)
{
    GETransformation transform;
    RenderLists::SimpleMap::iterator i;
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    for (i = objects.begin(); i != objects.end(); ++i) {
        RenderSimpleObject *object = (*i).second;

        if (object->mUnknown18 > 0.0f) {
            transform.SetX(object->mPosition.GetX());
            transform.SetY(object->mPosition.GetY());
            transform.SetZ(object->mPosition.GetZ() + kShadowHeight);
            DAT_009128fc->SetGraphicsPostModelTransform(transform);
            DAT_009128fc->SetGraphicsScale(object->mUnknown18);
            DAT_009128fc->PrepareTransforms();
            DAT_009128fc->GetMaterial(0)->SetTexture((*i).first, screen);
            DAT_009128fc->SetOpacity(object->mOpacity);
            DAT_00919794->Draw(DAT_009128fc, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
        }
    }
}

void EEROGroundShadows::FUN_00506d14(RenderLists::UnitMap &units)
{
    GETransformation transform;
    RenderLists::UnitMap::iterator i;
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    for (i = units.begin(); i != units.end(); ++i) {
        RenderUnit *unit = (*i).second;

        if (unit->mType == 10 || !(unit->mUnknownf0 > 0.0f))
            continue;

        GEModel *model = unit->mGraphic->mOtherModel;

        if (model == NULL)
            model = DAT_009128fc;
        KEPT cosine = unit->mTransform.GetElement(0, 0);
        float sine = unit->mTransform.GetElement(1, 0);

        transform.SetOrientationYPR(UMArcTan2(sine, cosine), 0.0f, 0.0f);
        transform.SetX(unit->mTransform.GetX());
        transform.SetY(unit->mTransform.GetY());
        transform.SetZ(unit->mGroundHeight + kShadowHeight);
        model->SetGraphicsPostModelTransform(transform);

        KEPT share = 1.0f - (unit->mTransform.GetZ() - unit->mGroundHeight) * kShadowShrinking;

        if (1.0f < share)
            share = 1.0f;
        KEPT size = EEUnitClass::FUN_005e7c16(unit->mIndex)->mField_e8;
        model->SetGraphicsScale(unit->mScale / size * unit->mUnknownf0 * share);
        model->SetOpacity(unit->mOpacity);
        model->GetMaterial(0)->SetTexture(unit->mGraphic->mOtherTexture, screen);
        model->PrepareTransforms();
        DAT_00919794->Draw(model, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
    }
}

void EEROGroundShadows::FUN_00506e94()
{
    DAT_009128fc->Dereference();
}
