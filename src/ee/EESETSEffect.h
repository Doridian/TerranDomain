// EESETSEffect: the tab of the effects on the scenario editor's page of the triggers (from RTTI). Not
// decompiled yet.
#ifndef EE_EESETSEFFECT_H
#define EE_EESETSEFFECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EESETSBaseObject.h"

class GEFont;
class UIForm;

class EESETSEffect : public EESETSBaseObject {
public:
    EESETSEffect(GEFont *font, UIForm *form, U32 &index);
    virtual ~EESETSEffect();
    virtual void FUN_0056d787();
    virtual void FUN_0056d87c();
    virtual void FUN_0056d8a0();
    virtual void FUN_0056d8c4();
    virtual void FUN_0056d8d5();
    virtual void FUN_0056da2f(std::vector<UWideString> &names);
    virtual void FUN_0056d8e7();
    virtual void FUN_0056d919();
    virtual void FUN_0056da41();
    virtual void FUN_0056da64();
    virtual void FUN_0056d88e();
    virtual void FUN_0056dbe0();
    virtual void FUN_0056dc8d();
    virtual void FUN_0056f1b0();

private:
    unsigned char mUnknownc[0x2c];
};

ASSERT_SIZE(EESETSEffect, 0x38);

#endif
