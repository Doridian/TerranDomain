#include "EEROUserInterface.h"

#include "../lle/GERasterizer.h"
#include "../lle/GESurface.h"
#include "../lle/UIManager.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "../common/NoItems.h"

// inline calls whose results nobody uses: each brings the limit nearer from which on the compiler calls
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

// The parts of the screen that the main form covers
const float kPanelWidth = 0.17f;
const float kPanelTop = 0.71666664f;
const float kMiddleRight = 0.8275f;

bool EEROUserInterface::DAT_00912ff0;
static GEViewport DAT_00912d68;    // all of the screen

EEROUserInterface::EEROUserInterface(UIManager *manager)
{
    mManager = manager;
}

EEROUserInterface::~EEROUserInterface()
{
}

void EEROUserInterface::FUN_00506fb9()
{
    mManager->CopyData();
    if (EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer] != NULL
        && ((((EEPlayer *)EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer])->mPredictedSelection != NULL
             && ((EEPlayer *)EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer])
                        ->mPredictedSelection->FUN_004039d7() != NULL)
            || ((EEPlayer *)EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer])->mUnknown9dc != NULL))
        DAT_00912ff0 = true;
    else
        DAT_00912ff0 = false;
}

// clears the z-buffer where the form's models are drawn
void EEROUserInterface::FUN_005067d4()
{
    GERectangle rectangle;
    GERectangle view = DAT_008d2768.GetViewRectangle();

    if (!DAT_0091986c && gUIManager->mUnknown12c->mUnknown5c0 != 0x11) {
        rectangle.SetLeft(DAT_009193fc * kMiddleRight);
        rectangle.SetTop(DAT_009193f8 * kPanelTop);
        rectangle.SetRight(view.GetRight());
        rectangle.SetBottom(view.GetBottom());
        DAT_00919794->ClearZBuffer(0.0f, rectangle, DAT_00919428);
        if (DAT_00912ff0) {
            rectangle.SetLeft(0.0f);
            rectangle.SetTop(DAT_009193f8 * kPanelTop);
            rectangle.SetRight(DAT_009193fc * kPanelWidth);
            rectangle.SetBottom(view.GetBottom());
            DAT_00919794->ClearZBuffer(0.0f, rectangle, DAT_00919428);
        }
    }
}

void EEROUserInterface::FUN_00508390()
{
    U32 fog = DAT_00919794->GetFog(DAT_00919428);
    float alphaTestingRefValue = DAT_00919794->GetAlphaTestingRefValue(DAT_00919428);

    SPEND4(kNoItems), SPEND4(kNoItems), SPEND4(kNoItems);
    DAT_00919794->SetFog(0, DAT_00919428);
    DAT_00919794->SetShadingColorSource(1, DAT_00919428);
    DAT_00919794->SetLighting(0, DAT_00919428);
    DAT_00919794->SetAlphaTestingRefValue(0.0f, DAT_00919428);
    DAT_00919794->SetZBuffer(0, DAT_00919428);
    DAT_00919794->SetCulling(kCullNone);

    GESurface *first = DAT_00919794->GetRenderTarget(DAT_00919428);
    GESurface *second = DAT_00919794->GetRenderTarget(DAT_00919428);
    float height = first->GetHeight();

    DAT_00912d68.SetViewRectangle(GERectangle(0.0f, 0.0f, second->GetWidth(), height));
    DAT_00919794->SetViewport(DAT_00912d68, DAT_00919428);
    mManager->DrawPolygons();
    DAT_00919794->SetFog(fog, DAT_00919428);
    DAT_00919794->SetAlphaTestingRefValue(alphaTestingRefValue, DAT_00919428);
}

void EEROUserInterface::FUN_0050dc3a()
{
    mManager->DrawText();
}
