// Values and strings as text that isn't readable at once: each 32 bits are
// rotated, XORed with a constant and written as 8 hexadecimal digits. The last
// 8 are a sum of all bytes (from lle's exports).
#ifndef LLE_UENCRYPTION_H
#define LLE_UENCRYPTION_H

#include "UString.h"

// a code is two values
LLE_API void UEEncryptAuthorizationCode(UString &code, UString &encrypted);
LLE_API void UEDecryptAuthorizationCode(UString &encrypted, U32 &first, U32 &second);
LLE_API void UEEncryptExpiration(U32 first, U32 second, UString &encrypted);
// key is which of the four constants to use. These append spaces to the
// string until its length is a multiple of 4; the decrypting ones return
// whether the sum is right
LLE_API bool UEDecryptExpiration(const UString &encrypted, U32 &first, U32 &second);
LLE_API void UEEncryptGUID(U32 value, UString &string, U32 key, UString &encrypted);
LLE_API bool UEDecryptGUID(const UString &encrypted, U32 key, U32 &value, UString &string);
LLE_API void UEEncryptUString(const UString &string, UString &encrypted);
LLE_API bool UEDecryptUString(const UString &encrypted, UString &string);

#endif
