// StdAfx.cpp: the object of the precompiled header (the file's name is VC6's usual
// one, not seen). It has a copy of each constant with a constructor in the headers
// that every file includes, and of the templates' static members there. No function,
// and nothing uses the constants: whoever does has a copy of his own.
#include "../lle/GELOD.h"
#include "../lle/U2DSparseArray.h"
#include "../lle/U2DSparseArrayPointContainerListHeader.h"
#include "../lle/UString.h"

static const UString DAT_008cf3b8("U2DPoint-X");
static const UString DAT_008cf418("U2DPoint-Y");
static const UString DAT_008cf3f8("U2DRectangle-Left");
static const UString DAT_008cf438("U2DRectangle-Top");
static const UString DAT_008cf3a8("U2DRectangle-Right");
static const UString DAT_008cf3e8("U2DRectangle-Bottom");
static const UString DAT_008cf3c8("U2DPolygon-PointCount");
static const UString DAT_008cf448("default");
static const UString DAT_008cf408(".civ");
static const UString DAT_008cf3d8("Civilizations");
static const UString DAT_008cf398("Default");
static const UString DAT_008cf428("Users");
