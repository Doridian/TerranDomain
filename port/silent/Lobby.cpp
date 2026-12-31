// The game's side of WON's lobby where there is none (docs/PORT.md, "The lobby"): it can't be entered, and shows nothing.
#include "../Replay.h"
#include "../../src/ee/EEWonNet.h"
#include "../../src/ee/LobbyWindow.h"
#include "../../src/ee/WONAPI.h"
#include "../../src/ee/WONCDKey.h"
#include "../../src/lle/NEProtocol.h"

bool FUN_0067e7c6() { return false; }
bool FUN_0067e7cc() { return false; }
void FUN_0067e7d2() {}
void FUN_0067c58f() {}
void FUN_0067e811() {}
void FUN_0067e81d() {}
void FUN_0067dcef() {}
void FUN_0067c6a0(bool) {}

// The tests have the players set up beforehand, as WON's lobby did
bool gHasLobbyStarted;
bool FUN_0067f2a5(bool isStarted) { return isStarted && gHasLobbyStarted; }

const UWideString &FUN_0067d702(NEProtocol *protocol, U32 adapter) { return protocol->GetLocalAddress(adapter); }

std::string FUN_006a17e0(const std::wstring &text) { return std::string(text.begin(), text.end()); }

EEWonNet::EEWonNet() : mAuthContext(NULL), mUnknown180(0xffff), mUnknown186(false), mUnknown18c(false) {}
EEWonNet::~EEWonNet() {}
void EEWonNet::FUN_004c676d(const UWideString &) {}
void EEWonNet::FUN_004c91a3(const char *, const char *) {}
void EEWonNet::FUN_004c9e16() {}
void EEWonNet::FUN_004ca0f5() {}
bool EEWonNet::FUN_004c86a0(S32) { return false; }
void EEWonNet::FUN_004c9df8(Class_004c2fc1 &) {}
void EEWonNet::FUN_004ca0fa() {}
void EEWonNet::FUN_004cb163(const Class_004c2fc1 &) {}
void EEWonNet::FUN_004ca0ff(U32) {}
void EEWonNet::FUN_004ca114() {}
void EEWonNet::FUN_005248d4() {}
void EEWonNet::FUN_004c5b24() {}
void EEWonNet::FUN_004c60b0(const std::wstring &, WONAPI::Class_006aca30) {}
void EEWonNet::FUN_004c6e58(const char *, const char *) {}
void EEWonNet::FUN_004c7a9b(const UWideString &, const UWideString &, const UWideString &, const UWideString &, bool) {}
void EEWonNet::FUN_004c8091(const char *, const char *) {}
void EEWonNet::FUN_004c881c(const char *, const char *) {}
void EEWonNet::FUN_004c8ccf() {}
void EEWonNet::FUN_004c8f0a(UIListBox<UWideString> *) {}
void EEWonNet::FUN_004ca123(const UWideString &, const UWideString &, bool) {}
void EEWonNet::FUN_004ca2e5() {}
void EEWonNet::FUN_004cab2a(const UWideString &) {}
void EEWonNet::FUN_004cb21a(EEUICWonNetRoomsBox *, UITextLabel *, UITextLabel *) {}

namespace WONAPI {

RefCount::~RefCount() {}
DirEntity::~DirEntity() {}
AuthContext::~AuthContext() {}

Class_006aca30 DirEntity::FUN_006db3d0() const { return Class_006aca30(); }

// the lobby's CD key: without a lobby there is none
CDKey::CDKey(const std::string &product) : mProduct(product), mUnknown18(false) {}
void CDKey::FUN_006aaae0() {}
bool CDKey::FUN_0068ae30(const std::string &) { return false; }
bool CDKey::FUN_0068bc00(S32, const char *) { return false; }
bool CDKey::FUN_0068bd70(S32, const char *) { return false; }

}
