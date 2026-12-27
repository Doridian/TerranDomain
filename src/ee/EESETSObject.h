// EESETSObject: the tab of the objects on the scenario editor's page of the triggers (from RTTI). Not
// decompiled yet.
#ifndef EE_EESETSOBJECT_H
#define EE_EESETSOBJECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EESETSBaseObject.h"

class GEFont;
class UIForm;

class EESETSObject : public EESETSBaseObject {
public:
    EESETSObject(GEFont *font, UIForm *form, U32 &index);
    virtual ~EESETSObject();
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
    virtual void FUN_0056dccf(const GE2DPoint &mouse);
    virtual void FUN_00581950();
    virtual void FUN_0058223d();

private:
    unsigned char mUnknownc[0xd4];
};

ASSERT_SIZE(EESETSObject, 0xe0);

#endif
