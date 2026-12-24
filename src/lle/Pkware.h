// PKWARE's Data Compression Library, which lle is linked with. The port has
// its own functions of the same names (tools/dcl.c does what explode does).
#ifndef LLE_PKWARE_H
#define LLE_PKWARE_H

#define CMP_IMPLODE_WORK_SIZE 36312
#define CMP_EXPLODE_WORK_SIZE 12596
#define CMP_BINARY 0

extern "C" {
typedef unsigned (*PkwareRead)(char *buffer, unsigned *size, void *parameter);
typedef void (*PkwareWrite)(char *buffer, unsigned *size, void *parameter);

// 0 if all went well.
unsigned implode(PkwareRead read, PkwareWrite write, char *work, void *parameter, unsigned *type,
                 unsigned *dictionarySize);
unsigned explode(PkwareRead read, PkwareWrite write, char *work, void *parameter);
}

#endif
