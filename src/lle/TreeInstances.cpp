// The members of the library's maps and sets that are functions of their own in the original,
// once for each type (docs/DECOMPILING.md, "The STL"). Those of a type that the linker folded
// with another's aren't here.
#ifndef PORT
#define LLE_EXPORTS_NOTHING
#define DINKUM_BODIES
#define DINKUM_ASSIGN

#include "../common/Types.h"
#include "ESProfile.h"
#include "FSArchive.h"
#include "GEDeviceContext.h"
#include "NEMessageManager.h"
#include "NESynchronousServer.h"
#include "UString.h"
#include "UWideString.h"

#include <deque>
#include <map>
#include <set>

class FSPersistent;
class GEModel;
class GETexture;
class SESMInstanceNode;
class UIEvent;
class UReferenceCounter;

typedef UString Key1;
typedef std::pair<const Key1, U32> Value1;
typedef std::tree<Key1, Value1, std::less<Key1>, std::allocator<Value1> > Tree1;

typedef S32 Key2;
typedef std::pair<const Key2, FSPersistent *> Value2;
typedef std::tree<Key2, Value2, std::less<Key2>, std::allocator<Value2> > Tree2;

typedef UString Key3;
typedef std::pair<const Key3, GETexture *> Value3;
typedef std::tree<Key3, Value3, std::less<Key3>, std::allocator<Value3> > Tree3;

typedef U32 Key4;
typedef std::pair<const Key4, S32> Value4;
typedef std::tree<Key4, Value4, std::less<Key4>, std::allocator<Value4> > Tree4;

typedef UString Key5;
typedef std::pair<const Key5, GEModel *> Value5;
typedef std::tree<Key5, Value5, std::less<Key5>, std::allocator<Value5> > Tree5;

typedef unsigned char Key6;
typedef std::pair<const Key6, NECDIPlayer> Value6;
typedef std::tree<Key6, Value6, std::less<Key6>, std::allocator<Value6> > Tree6;

typedef unsigned char Key7;
typedef std::pair<const Key7, unsigned char> Value7;
typedef std::tree<Key7, Value7, std::less<Key7>, std::allocator<Value7> > Tree7;

typedef U32 Key8;
typedef std::pair<const Key8, std::multimap<U32, unsigned char> > Value8;
typedef std::tree<Key8, Value8, std::less<Key8>, std::allocator<Value8> > Tree8;

typedef U32 Key9;
typedef std::pair<const Key9, SESMInstanceNode *> Value9;
typedef std::tree<Key9, Value9, std::less<Key9>, std::allocator<Value9> > Tree9;

typedef U32 Key10;
typedef std::pair<const Key10, UIEvent *> Value10;
typedef std::tree<Key10, Value10, std::less<Key10>, std::allocator<Value10> > Tree10;

typedef float Key11;
typedef std::pair<const Key11, UWideString> Value11;
typedef std::tree<Key11, Value11, std::less<Key11>, std::allocator<Value11> > Tree11;

typedef UString Key12;
typedef std::pair<const Key12, FSArchive::ArchivedFile> Value12;
typedef std::tree<Key12, Value12, std::less<Key12>, std::allocator<Value12> > Tree12;

typedef UWideString Key13;
typedef std::pair<const Key13, UWideString> Value13;
typedef std::tree<Key13, Value13, std::less<Key13>, std::allocator<Value13> > Tree13;

typedef GETexture *Key14;
typedef std::pair<const Key14, U32> Value14;
typedef std::tree<Key14, Value14, std::less<Key14>, std::allocator<Value14> > Tree14;

typedef unsigned char Key15;
typedef std::pair<const Key15, bool> Value15;
typedef std::tree<Key15, Value15, std::less<Key15>, std::allocator<Value15> > Tree15;

typedef U32 Key16;
typedef std::pair<const Key16, unsigned char> Value16;
typedef std::tree<Key16, Value16, std::less<Key16>, std::allocator<Value16> > Tree16;

typedef U32 Key17;
typedef std::pair<const Key17, UString> Value17;
typedef std::tree<Key17, Value17, std::less<Key17>, std::allocator<Value17> > Tree17;

typedef UWideString Key18;
typedef std::pair<const Key18, ESProfileHistory> Value18;
typedef std::tree<Key18, Value18, std::less<Key18>, std::allocator<Value18> > Tree18;

typedef UString Key19;
typedef Key19 Value19;
typedef std::tree<Key19, Value19, std::less<Key19>, std::allocator<Value19> > Tree19;

typedef S32 Key20;
typedef std::pair<const Key20, std::pair<S32, S32> > Value20;
typedef std::tree<Key20, Value20, std::less<Key20>, std::allocator<Value20> > Tree20;

typedef unsigned char Key21;
typedef std::pair<const Key21, NEPlayerTiming *> Value21;
typedef std::tree<Key21, Value21, std::less<Key21>, std::allocator<Value21> > Tree21;

typedef unsigned char Key22;
typedef std::pair<const Key22, std::deque<NEXferFile *> *> Value22;
typedef std::tree<Key22, Value22, std::less<Key22>, std::allocator<Value22> > Tree22;

typedef UReferenceCounter *Key23;
typedef std::pair<const Key23, std::map<const char *, U32> *> Value23;
typedef std::tree<Key23, Value23, std::less<Key23>, std::allocator<Value23> > Tree23;

typedef const char *Key24;
typedef std::pair<const Key24, U32> Value24;
typedef std::tree<Key24, Value24, std::less<Key24>, std::allocator<Value24> > Tree24;

typedef float Key25;
typedef std::pair<const Key25, std::pair<S32, S32> > Value25;
typedef std::tree<Key25, Value25, std::less<Key25>, std::allocator<Value25> > Tree25;

typedef HWND__ *Key26;
typedef std::pair<const Key26, GEDeviceContext::GEDCCriticalSection> Value26;
typedef std::tree<Key26, Value26, std::less<Key26>, std::allocator<Value26> > Tree26;

typedef U32 Key27;
typedef std::pair<const Key27, std::map<UReferenceCounter *, std::map<const char *, U32> *> *> Value27;
typedef std::tree<Key27, Value27, std::less<Key27>, std::allocator<Value27> > Tree27;

typedef U32 Key28;
typedef std::pair<const Key28, U32> Value28;
typedef std::tree<Key28, Value28, std::less<Key28>, std::allocator<Value28> > Tree28;

#include "../dinkum/TreeInstances.h"
struct TreeInstances {
#include "TreeInstances.inl"
};
#include "../dinkum/TreeInstances.h"
#include "TreeInstances.inl"

#endif
