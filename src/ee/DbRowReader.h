// Reading a row of a table. The original reads it into the struct as it is;
// the port takes it apart field by field (DbRows.cpp).
#ifndef EE_DBROWREADER_H
#define EE_DBROWREADER_H

#include "../common/Types.h"
#include "../lle/FSFile.h"

#ifdef PORT
#include <string.h>

// The fields of a row, one after another as they lie in the file: they have no
// gaps, for the compiler's padding is a field of its own.
class DbRowReader {
public:
    DbRowReader(const unsigned char *bytes) { mAt = bytes; }

    void Get(U32 &value)
    {
        value = (U32)mAt[0] | (U32)mAt[1] << 8 | (U32)mAt[2] << 16 | (U32)mAt[3] << 24;
        mAt += 4;
    }
    void Get(S32 &value)
    {
        U32 bits;
        Get(bits);
        value = (S32)bits;
    }
    void Get(float &value)
    {
        U32 bits;
        Get(bits);
        memcpy(&value, &bits, sizeof(value));
    }
    void Get(unsigned char &value) { value = *mAt++; }
    void Get(char &value) { value = (char)*mAt++; }
    void Get(bool &value) { value = *mAt++ != 0; }
    void Skip(U32 count) { mAt += count; }
    template <class T, U32 kCount>
    void Get(T (&values)[kCount])
    {
        for (U32 i = 0; i < kCount; i++)
            Get(values[i]);
    }

private:
    const unsigned char *mAt;
};
#endif

template <class Row>
inline S32 DbReadRow(FSFile &file, Row &row, U32 &read)
{
#ifdef PORT
    unsigned char bytes[sizeof(Row)];                       // at least as long as in the file
    S32 result = file.Read(bytes, Row::GetFileSize(), read);
    if (result == 0) {
        DbRowReader from(bytes);
        row.Read(from);
    }
    return result;
#else
    return file.Read((unsigned char *)&row, sizeof(row), read);
#endif
}

// The same through FSFile's Read for bytes, which some loaders use.
template <class Row>
inline S32 DbReadRowBytes(FSFile &file, Row &row, U32 &read)
{
#ifdef PORT
    return DbReadRow(file, row, read);
#else
    return file.Read((char *)&row, sizeof(row), read);
#endif
}

#endif
