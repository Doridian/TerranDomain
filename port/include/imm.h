// The input method's functions, for text that is composed (Chinese, Japanese, Korean). See windows.h.
#ifndef TD_IMM_H
#define TD_IMM_H

#include "windows.h"

struct HIMC__;
typedef HIMC__ *HIMC;

#define NI_COMPOSITIONSTR 0x0015
#define NI_SETCANDIDATE_PAGESIZE 0x0017
#define CPS_CANCEL 0x0004
#define GCS_COMPSTR 0x0008
#define GCS_COMPATTR 0x0010
#define GCS_CURSORPOS 0x0080
#define GCS_RESULTSTR 0x0800
#define ATTR_TARGET_CONVERTED 0x01
#define ATTR_TARGET_NOTCONVERTED 0x03
#define IMN_CLOSESTATUSWINDOW 0x0001
#define IMN_OPENSTATUSWINDOW 0x0002
#define IMN_CHANGECANDIDATE 0x0003
#define IMN_CLOSECANDIDATE 0x0004
#define IMN_OPENCANDIDATE 0x0005
#define IMN_SETCONVERSIONMODE 0x0006
#define IMN_SETSENTENCEMODE 0x0007
#define IMN_SETOPENSTATUS 0x0008
#define IMN_GUIDELINE 0x000d
struct CANDIDATELIST { DWORD dwSize, dwStyle, dwCount, dwSelection, dwPageStart, dwPageSize, dwOffset[1]; };

extern "C" {
//: input method
HIMC ImmGetContext(HWND);
BOOL ImmReleaseContext(HWND, HIMC);
BOOL ImmSetOpenStatus(HIMC, BOOL);
BOOL ImmNotifyIME(HIMC, DWORD action, DWORD index, DWORD value);
LONG ImmGetCompositionString(HIMC, DWORD what, void *text, DWORD size);
DWORD ImmGetCandidateList(HIMC, DWORD index, CANDIDATELIST *, DWORD size);
}

#endif
