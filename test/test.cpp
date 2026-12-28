// SPDX-License-Identifier: 0BSD
// Tests of the C++ interface, a thin layer over the C interface (see test.c)
#include "../base64.h"
#include <cstdio>
#include <string>

static int Failed = 0;
static int Count = 0;

static void check(const std::string& Result, const std::string& Expected, const char* Name)
{
    Count++;
    if (Result != Expected)
    {
        Failed++;
        std::printf("FAILED: %s\n", Name);
    }
}

int main()
{
    check(Base64::encode(""), "", "encode, empty");
    check(Base64::encode("f"), "Zg==", "encode, 1 byte");
    check(Base64::encode("fo"), "Zm8=", "encode, 2 bytes");
    check(Base64::encode("foobar"), "Zm9vYmFy", "encode, 6 bytes");
    check(Base64::decode(""), "", "decode, empty");
    check(Base64::decode("Zg=="), "f", "decode, 1 byte");
    check(Base64::decode("Zm8="), "fo", "decode, 2 bytes");
    check(Base64::decode("Zm9vYmFy"), "foobar", "decode, 6 bytes");
    check(Base64::decode("Zm9v\r\nYmE"), "fooba", "decode, line break and no padding");
    check(Base64::decode("Zm9v*mFy"), "foo", "decode, invalid character");
    check(Base64::decode("===="), "", "decode, only padding");

    std::string Binary;
    for (int i = 0; i < 1000; i++)
    {
        Binary += (char)(unsigned char)(i * 7);
        check(Base64::decode(Base64::encode(Binary)), Binary, "round trip, binary content");
    }

    std::printf("C++ interface: %d checks, %d failed\n", Count, Failed);
    return Failed ? 1 : 0;
}
