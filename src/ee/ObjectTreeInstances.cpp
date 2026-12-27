// The members of the library's maps and sets that are functions of their own in
// the original, once for each type (docs/DECOMPILING.md, "The STL"): those whose
// keys are pointers, floats and objects. Those of a type that the linker folded with
// another's aren't here.
#ifndef PORT
#define DINKUM_BODIES

#include "../common/Types.h"
#include "EEAIPathArea.h"
#include "EECPASTargetUnit.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPILocation.h"
#include "EECPMilitaryAidPackage.h"
#include "EEComplexUnit.h"
#include "EEEffect.h"
#include "EERenderObject.h"
#include "EEUnit.h"
#include "EEUnitAction.h"
#include "ModelPoints.h"
#include "../lle/GEModel.h"
#include "../lle/GETexture.h"
#include "../lle/U2DPoint.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"

#include <deque>
#include <map>
#include <set>
#include <vector>

typedef EEAIPathArea *Key1;
typedef Key1 Value1;
typedef std::tree<Key1, Value1, std::less<Key1>, std::allocator<Value1> > Tree1;

typedef EEComplexUnit *Key2;
typedef Key2 Value2;
typedef std::tree<Key2, Value2, std::less<Key2>, std::allocator<Value2> > Tree2;

typedef EEUnit *Key3;
typedef std::pair<const Key3, U32> Value3;
typedef std::tree<Key3, Value3, std::less<Key3>, std::allocator<Value3> > Tree3;

typedef GEModel *Key4;
typedef std::pair<const Key4, ModelPoints_00570597 *> Value4;
typedef std::tree<Key4, Value4, std::less<Key4>, std::allocator<Value4> > Tree4;

typedef GETexture *Key5;
typedef std::pair<const Key5, std::deque<EEEffect *> > Value5;
typedef std::tree<Key5, Value5, std::less<Key5>, std::allocator<Value5> > Tree5;

typedef GETexture *Key6;
typedef std::pair<const Key6, RenderSimpleObject *> Value6;
typedef std::tree<Key6, Value6, std::less<Key6>, std::allocator<Value6> > Tree6;

typedef GETexture *Key7;
typedef std::pair<const Key7, RenderUnit *> Value7;
typedef std::tree<Key7, Value7, std::less<Key7>, std::allocator<Value7> > Tree7;

typedef U2DPoint<S32> Key8;
typedef Key8 Value8;
typedef std::tree<Key8, Value8, std::less<Key8>, std::allocator<Value8> > Tree8;

typedef U2DPoint<S32> Key9;
typedef std::pair<const Key9, S32> Value9;
typedef std::tree<Key9, Value9, std::less<Key9>, std::allocator<Value9> > Tree9;

typedef U2DPoint<S32> Key10;
typedef std::pair<const Key10, U32> Value10;
typedef std::tree<Key10, Value10, std::less<Key10>, std::allocator<Value10> > Tree10;

typedef U2DPoint<S32> Key11;
typedef std::pair<const Key11, EECPThreat> Value11;
typedef std::tree<Key11, Value11, std::less<Key11>, std::allocator<Value11> > Tree11;

typedef UString Key12;
typedef Key12 Value12;
typedef std::tree<Key12, Value12, std::less<Key12>, std::allocator<Value12> > Tree12;

typedef UString Key13;
typedef std::pair<const Key13, U32> Value13;
typedef std::tree<Key13, Value13, std::less<Key13>, std::allocator<Value13> > Tree13;

typedef UString Key14;
typedef std::pair<const Key14, std::map<U32, EEUnitAction *> *> Value14;
typedef std::tree<Key14, Value14, std::less<Key14>, std::allocator<Value14> > Tree14;

typedef float Key15;
typedef std::pair<const Key15, EECPASTargetUnit *> Value15;
typedef std::tree<Key15, Value15, std::greater<Key15>, std::allocator<Value15> > Tree15;

typedef float Key16;
typedef std::pair<const Key16, EECPAttackSubGroupUnit *> Value16;
typedef std::tree<Key16, Value16, std::less<Key16>, std::allocator<Value16> > Tree16;

typedef float Key17;
typedef std::pair<const Key17, EECPILocation> Value17;
typedef std::tree<Key17, Value17, std::greater<Key17>, std::allocator<Value17> > Tree17;

typedef float Key18;
typedef std::pair<const Key18, EEComplexUnit *> Value18;
typedef std::tree<Key18, Value18, std::greater<Key18>, std::allocator<Value18> > Tree18;

typedef float Key19;
typedef std::pair<const Key19, EEComplexUnit *> Value19;
typedef std::tree<Key19, Value19, std::less<Key19>, std::allocator<Value19> > Tree19;

typedef float Key20;
typedef std::pair<const Key20, UWideString> Value20;
typedef std::tree<Key20, Value20, std::less<Key20>, std::allocator<Value20> > Tree20;

typedef UWideString Key21;
typedef std::pair<const Key21, U32> Value21;
typedef std::tree<Key21, Value21, std::less<Key21>, std::allocator<Value21> > Tree21;

#include "../dinkum/TreeInstances.h"
struct TreeInstances {
#include "ObjectTreeInstances.inl"
};
#include "../dinkum/TreeInstances.h"
#include "ObjectTreeInstances.inl"

#endif
