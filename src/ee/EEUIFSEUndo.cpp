#include "EEUIFSEUndo.h"

#include "EEUserInterface.h"
#include "EmpireEarth.h"

EEUIFSEUndo::EEUIFSEUndo(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GE2DPoint &location,
                         U32 width, U32 height, UIForm *form, U32 index)
    : UIButton(id, normal, focused, pressed, GERectangle(location, width, height), form, index, 0)
{
    mAction = new EEAUndo;
}

void EEUIFSEUndo::ButtonUp()
{
    gUserInterfaceThread->FUN_0066192f(mAction);
    UIButton::ButtonUp();
}
