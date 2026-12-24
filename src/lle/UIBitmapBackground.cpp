#include "UIBitmapBackground.h"

#include "ErrorSystem.h"
#include "GERasterizer.h"
#include "GETexture.h"
#include "UIForm.h"
#include "UIManager.h"

UIBitmapBackground::UIBitmapBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                                       const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                                       U32 drawPriority, bool isVisible)
    : UITextureBackground(id, textureFileName, description, textureRectangle, layout, form, drawPriority, isVisible)
{
    mBitmap = new GEBitmap;
}

UIBitmapBackground::~UIBitmapBackground()
{
    mBitmap->Dereference();
}

S32 UIBitmapBackground::DrawBackground(const GERectangle &rectangle)
{
    S32 result = keseOK;
    GERectangle part;

    if (rectangle.And(mRectangle, part))
        result = DrawStrectchedBackground(mRectangle, part);
    return result;
}

S32 UIBitmapBackground::DrawStrectchedBackground(const GERectangle &whole, const GERectangle &rectangle)
{
    mBitmap->ComputeStretchedCoordsAndScale(whole, rectangle, mTextureRectangle, mForm->GetManager()->GetScreen());
    mBitmap->SetLocation(rectangle.GetTopLeft());
    return mForm->GetManager()->GetRasterizer()->Draw(mBitmap, mForm->GetManager()->GetScreen());
}

S32 UIBitmapBackground::LoadBackground()
{
    GETextureDescription description = mTextureDescription;
    U32 screen = mForm->GetManager()->GetScreen();
    GETextureManager *manager = mForm->GetManager()->GetRasterizer()->GetScreen(screen)->GetTextureManager();

    if (mTextureFileName.GetLength() > 0) {
        GETexture *texture = manager->LoadTexture(mTextureFileName, description);
        texture->SetStageAlphaMode(2, -1);
        texture->SetStageColorMode(2, -1);
        texture->SetStageMinFilterMode(1, -1);
        texture->SetStageMagFilterMode(1, -1);
        texture->SetStageMipFilterMode(1, -1);
        texture->SetStageMipMapBias(-0.75f, -1);
        texture->SetStageTextureAddressingMode(0, -1);
        mBitmap->SetTexture(texture, screen);
    }
    return keseOK;
}

void UIBitmapBackground::SetBitmapTexture(GETexture *texture)
{
    mForm->LockDrawBackground();
    mBitmap->SetTexture(texture, mForm->GetManager()->GetScreen());
    mForm->UnlockDrawBackground();
}

S32 UIBitmapBackground::UnloadBackground()
{
    U32 screen = mForm->GetManager()->GetScreen();

    if (mBitmap->GetTexture(screen) != 0)
        mBitmap->SetTexture(0, screen);
    return keseOK;
}
