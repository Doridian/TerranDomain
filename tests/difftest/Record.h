// What a test has Put, for the native build (docs/DECOMPILING.md, "The same
// tests natively"): the kind, then the value in 4 or 8 bytes, or the count of
// bytes and these.
#ifndef DIFFTEST_RECORD_H
#define DIFFTEST_RECORD_H

#include "../../src/common/Types.h"

enum RecordKind {
    kRecordNumber = 'n',
    kRecordFloat = 'f',
    kRecordDouble = 'd',
    kRecordBytes = 'b',
    kRecordFloats = 'F',
    kRecordText = 't',
    kRecordLeftOut = '-'        // the case ends here
};

void HashRecord(const char *record, U32 size, U32 *hash);

#endif
