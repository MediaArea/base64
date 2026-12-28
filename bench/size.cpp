// SPDX-License-Identifier: 0BSD
// Smallest program using 1 function of 1 library, for measuring its size (see size.sh)
// CODEC: index of the library, same order as in bench.cpp, or nothing for the program which does nothing
// DECODE: 0 for encoding, 1 for decoding
// STRING: 1 if the function returns a string, 0 if it writes in a buffer
#include <cstddef>
#include <string>

#ifndef CODEC
    #if STRING
        static std::string test(const std::string&) { return std::string(); }
    #else
        static size_t test(char*, const char*, size_t) { return 0; }
    #endif
#elif CODEC == 0
    #include "../base64.h"
    static size_t test(char* Out, const char* In, size_t Size) { return DECODE ? Base64_decode(Out, In, Size) : Base64_encode(Out, In, Size); }
#elif CODEC == 1
    #include "../base64.h"
    static std::string test(const std::string& In) { return DECODE ? Base64::decode(In) : Base64::encode(In); }
#elif CODEC == 2
    #include "cpp-base64/base64.h"
    static std::string test(const std::string& In) { return DECODE ? base64_decode(In) : base64_encode(In); }
#elif CODEC == 3
    #include "tobiaslocker/include/base64.hpp"
    static std::string test(const std::string& In) { return DECODE ? base64::from_base64(In) : base64::to_base64(In); }
#elif CODEC == 4
    #include "stringencoders/src/modp_b64.h"
    static size_t test(char* Out, const char* In, size_t Size) { return DECODE ? modp_b64_decode(Out, In, Size) : modp_b64_encode(Out, In, Size); }
#elif CODEC == 5
    #include <openssl/evp.h>
    static size_t test(char* Out, const char* In, size_t Size)
    {
        return (size_t)(DECODE ? EVP_DecodeBlock((unsigned char*)Out, (const unsigned char*)In, (int)Size) : EVP_EncodeBlock((unsigned char*)Out, (const unsigned char*)In, (int)Size));
    }
#else
    #include "aklomp/include/libbase64.h"
    static size_t test(char* Out, const char* In, size_t Size)
    {
        size_t Out_Size = 0;
        if (DECODE)
            base64_decode(In, Size, Out, &Out_Size, 0);
        else
            base64_encode(In, Size, Out, &Out_Size, 0);
        return Out_Size;
    }
#endif

char Buffer[1000];
int main(int, char* argv[])
{
    const std::string In(argv[0]);
#if STRING
    return (int)test(In).size();
#else
    return (int)test(Buffer, In.data(), In.size());
#endif
}
