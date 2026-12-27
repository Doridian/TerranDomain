// The members of the library's maps and sets that are functions of their own in
// the original, once for each type (docs/DECOMPILING.md, "The STL"): those whose
// keys are U32. Those of a type that the linker folded with
// another's aren't here.
#ifndef PORT
#define DINKUM_BODIES

#include "../common/Types.h"
#include "EEAIArea.h"
#include "EEAIFOPAvailablePersonnelGatherer.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPIntelligence.h"
#include "EECPMilitaryAidPackage.h"
#include "EEComplexUnit.h"
#include "EEEffect.h"
#include "EEGraphicObject.h"
#include "EEGraphicalGoal.h"
#include "EEPlayer.h"
#include "EEUnit.h"
#include "EEUnitAction.h"
#include "EEWorld.h"
#include "../lle/GE3DPoint.h"
#include "../lle/U2DPoint.h"
#include "../lle/UString.h"

#include <deque>
#include <map>
#include <set>
#include <vector>

typedef U32 Key1;
typedef Key1 Value1;
typedef std::tree<Key1, Value1, std::less<Key1>, std::allocator<Value1> > Tree1;

typedef U32 Key2;
typedef std::pair<const Key2, S32 *> Value2;
typedef std::tree<Key2, Value2, std::less<Key2>, std::allocator<Value2> > Tree2;

typedef U32 Key3;
typedef std::pair<const Key3, U32> Value3;
typedef std::tree<Key3, Value3, std::less<Key3>, std::allocator<Value3> > Tree3;

typedef U32 Key4;
typedef std::pair<const Key4, Class_00532ba5> Value4;
typedef std::tree<Key4, Value4, std::less<Key4>, std::allocator<Value4> > Tree4;

typedef U32 Key5;
typedef std::pair<const Key5, EEAIArea *> Value5;
typedef std::tree<Key5, Value5, std::less<Key5>, std::allocator<Value5> > Tree5;

typedef U32 Key6;
typedef std::pair<const Key6, EECPAttackSubGroupUnit *> Value6;
typedef std::tree<Key6, Value6, std::less<Key6>, std::allocator<Value6> > Tree6;

typedef U32 Key7;
typedef std::pair<const Key7, EECPIntelligencePlayerFile *> Value7;
typedef std::tree<Key7, Value7, std::less<Key7>, std::allocator<Value7> > Tree7;

typedef U32 Key8;
typedef std::pair<const Key8, EECPMilitaryAidPackage *> Value8;
typedef std::tree<Key8, Value8, std::less<Key8>, std::allocator<Value8> > Tree8;

typedef U32 Key9;
typedef std::pair<const Key9, EEComplexUnit *> Value9;
typedef std::tree<Key9, Value9, std::less<Key9>, std::allocator<Value9> > Tree9;

typedef U32 Key10;
typedef std::pair<const Key10, EEEffect *> Value10;
typedef std::tree<Key10, Value10, std::less<Key10>, std::allocator<Value10> > Tree10;

typedef U32 Key11;
typedef std::pair<const Key11, EEGraphicObject *> Value11;
typedef std::tree<Key11, Value11, std::less<Key11>, std::allocator<Value11> > Tree11;

typedef U32 Key12;
typedef std::pair<const Key12, EEUnit *> Value12;
typedef std::tree<Key12, Value12, std::less<Key12>, std::allocator<Value12> > Tree12;

typedef U32 Key13;
typedef std::pair<const Key13, EEUnitAction *> Value13;
typedef std::tree<Key13, Value13, std::less<Key13>, std::allocator<Value13> > Tree13;

typedef U32 Key14;
typedef std::pair<const Key14, GE3DPoint> Value14;
typedef std::tree<Key14, Value14, std::less<Key14>, std::allocator<Value14> > Tree14;

typedef U32 Key15;
typedef std::pair<const Key15, UString> Value15;
typedef std::tree<Key15, Value15, std::less<Key15>, std::allocator<Value15> > Tree15;

typedef U32 Key16;
typedef std::pair<const Key16, std::deque<EEComplexUnit *> *> Value16;
typedef std::tree<Key16, Value16, std::less<Key16>, std::allocator<Value16> > Tree16;

typedef U32 Key17;
typedef std::pair<const Key17, std::map<U32, std::vector<EEGraphicalGoal> > > Value17;
typedef std::tree<Key17, Value17, std::less<Key17>, std::allocator<Value17> > Tree17;

typedef U32 Key18;
typedef std::pair<const Key18, std::map<U2DPoint<S32>, U32> *> Value18;
typedef std::tree<Key18, Value18, std::less<Key18>, std::allocator<Value18> > Tree18;

typedef U32 Key19;
typedef std::pair<const Key19, std::vector<U32> *> Value19;
typedef std::tree<Key19, Value19, std::less<Key19>, std::allocator<Value19> > Tree19;

typedef U32 Key20;
typedef std::pair<const Key20, std::vector<U32> > Value20;
typedef std::tree<Key20, Value20, std::less<Key20>, std::allocator<Value20> > Tree20;

typedef U32 Key21;
typedef std::pair<const Key21, std::vector<EEGraphicalGoal> > Value21;
typedef std::tree<Key21, Value21, std::less<Key21>, std::allocator<Value21> > Tree21;

typedef U32 Key22;
typedef std::pair<const Key22, EEAIFOPAvailablePersonnelGatherer::Units> Value22;
typedef std::tree<Key22, Value22, std::less<Key22>, std::allocator<Value22> > Tree22;

typedef U32 Key23;
typedef std::pair<const Key23, EEGraphicObject::ModelPointsMap *> Value23;
typedef std::tree<Key23, Value23, std::less<Key23>, std::allocator<Value23> > Tree23;

typedef U32 Key24;
typedef std::pair<const Key24, EEQueuedImprovement> Value24;
typedef std::tree<Key24, Value24, std::less<Key24>, std::allocator<Value24> > Tree24;

typedef U32 Key25;
typedef std::pair<const Key25, Unused_004644c9> Value25;
typedef std::tree<Key25, Value25, std::less<Key25>, std::allocator<Value25> > Tree25;

typedef U32 Key26;
typedef std::pair<const Key26, S32> Value26;
typedef std::tree<Key26, Value26, std::less<Key26>, std::allocator<Value26> > Tree26;

#include "TreeInstances.h"
struct TreeInstances {
#include "U32TreeInstances.inl"
};
#include "TreeInstances.h"
#include "U32TreeInstances.inl"

#endif
