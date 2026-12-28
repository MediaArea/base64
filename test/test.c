/* SPDX-License-Identifier: 0BSD */
/* Tests of the C interface, also valid C++ */
#include "../base64.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int Failed = 0;
static int Count = 0;

static void check(int Condition, const char* Name, const char* Detail)
{
    Count++;
    if (!Condition)
    {
        Failed++;
        printf("FAILED: %s: \"%s\"\n", Name, Detail);
    }
}

/* Buffers have exactly the documented size, so tools like AddressSanitizer catch any overflow */
static void* alloc(size_t Size)
{
    void* Buffer = malloc(Size ? Size : 1);
    if (!Buffer)
        exit(2);
    return Buffer;
}

static int encodes_to(const void* In, size_t In_Size, const char* Expected, size_t Expected_Size)
{
    char* Out = (char*)alloc(BASE64_ENCODED_SIZE(In_Size));
    const size_t Out_Size = Base64_encode(Out, In, In_Size);
    const int Result = Out_Size == BASE64_ENCODED_SIZE(In_Size) && Out_Size == Expected_Size && !memcmp(Out, Expected, Out_Size);
    free(Out);
    return Result;
}

static int decodes_to(const char* In, size_t In_Size, const void* Expected, size_t Expected_Size)
{
    void* Out = alloc(BASE64_DECODED_SIZE_MAX(In_Size));
    const size_t Out_Size = Base64_decode(Out, In, In_Size);
    const int Result = Out_Size == Expected_Size && !memcmp(Out, Expected, Out_Size);
    free(Out);
    return Result;
}

/* Slow and simple versions, for comparison */
static const char Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static size_t reference_encode(char* Out, const unsigned char* In, size_t In_Size)
{
    size_t Out_Size = 0, Bit, i;
    for (Bit = 0; Bit < In_Size * 8; Bit += 6)
    {
        int Value = 0;
        for (i = Bit; i < Bit + 6; i++)
            Value = Value * 2 + (i < In_Size * 8 ? (In[i / 8] >> (7 - i % 8)) & 1 : 0);
        Out[Out_Size++] = Alphabet[Value];
    }
    while (Out_Size % 4)
        Out[Out_Size++] = '=';
    return Out_Size;
}
static size_t reference_decode(unsigned char* Out, const char* In, size_t In_Size)
{
    size_t Bits = 0, i;
    int Bit;
    memset(Out, 0, In_Size + 1);
    for (i = 0; i < In_Size; i++)
    {
        const char* Pos;
        if (In[i] == ' ' || In[i] == '\t' || In[i] == '\r' || In[i] == '\n')
            continue;
        Pos = In[i] ? strchr(Alphabet, In[i]) : NULL;
        if (!Pos)
            break;
        for (Bit = 5; Bit >= 0; Bit--, Bits++)
            if (((Pos - Alphabet) >> Bit) & 1)
                Out[Bits / 8] = (unsigned char)(Out[Bits / 8] | (0x80 >> (Bits % 8)));
    }
    return Bits / 8;
}

static unsigned int Seed = 1;
static unsigned int next_random(void)
{
    Seed = Seed * 1103515245u + 12345u;
    return (Seed >> 16) & 0x7FFF;
}

static void test_vectors(void)
{
    /* RFC 4648 section 10, then the 2 last characters of the alphabet */
    static const char* const Vectors[][2] =
    {
        { "", "" },
        { "f", "Zg==" },
        { "fo", "Zm8=" },
        { "foo", "Zm9v" },
        { "foob", "Zm9vYg==" },
        { "fooba", "Zm9vYmE=" },
        { "foobar", "Zm9vYmFy" },
        { "\xFB\xEF\xFF", "++//" },
    };
    size_t i;
    for (i = 0; i < sizeof(Vectors) / sizeof(*Vectors); i++)
    {
        const char* Raw = Vectors[i][0];
        const char* Encoded = Vectors[i][1];
        check(encodes_to(Raw, strlen(Raw), Encoded, strlen(Encoded)), "encode vector", Encoded);
        check(decodes_to(Encoded, strlen(Encoded), Raw, strlen(Raw)), "decode vector", Encoded);
    }
}

static void test_decode_lenient(void)
{
    static const char* const Vectors[][3] =
    {
        { "no padding, 1 byte",             "Zg",               "f" },
        { "no padding, 2 bytes",            "Zm8",              "fo" },
        { "LF",                             "Zm9v\nYmFy",       "foobar" },
        { "CR LF",                          "Zm9v\r\nYmFy\r\n", "foobar" },
        { "spaces and tab in a group",      " Z m\t9 v",        "foo" },
        { "space before padding",           "Zg ==",            "f" },
        { "only spaces",                    " \t\r\n",          "" },
        { "only padding",                   "====",             "" },
        { "lone last character",            "Zm9vY",            "foo" },
        { "data after padding",             "Zg==Zm9v",         "f" },
        { "invalid character",              "Zm9v*mFy",         "foo" },
        { "invalid character in a group",   "Zm9vYm*y",         "foob" },
        { "URL alphabet is invalid",        "Zm9v-_",           "foo" },
        { "non-ASCII character",            "Zm9v\xC3\xA9",     "foo" },
    };
    size_t i;
    for (i = 0; i < sizeof(Vectors) / sizeof(*Vectors); i++)
        check(decodes_to(Vectors[i][1], strlen(Vectors[i][1]), Vectors[i][2], strlen(Vectors[i][2])), "decode", Vectors[i][0]);
    check(decodes_to("Zm9v\0Zm9v", 9, "foo", 3), "decode", "null character");
}

/* Each byte value at each position of the first 3 groups */
static void test_all_characters(void)
{
    unsigned char Expected[13];
    char In[12];
    int Char, Pos;
    int Same = 1;
    for (Char = 0; Char < 256; Char++)
        for (Pos = 0; Pos < 12; Pos++)
        {
            memcpy(In, "Zm9vYmFyZm9v", 12);
            In[Pos] = (char)Char;
            Same &= decodes_to(In, 12, Expected, reference_decode(Expected, In, 12));
        }
    check(Same, "compare with reference", "all characters");
}

/* Random content of each size, then with spaces, corruption and truncation */
static void test_random(void)
{
    enum { Size_Max = 300, Encoded_Max = (Size_Max + 2) / 3 * 4 };
    unsigned char Raw[Size_Max];
    char Encoded[Encoded_Max];
    char Modified[Encoded_Max * 2];
    unsigned char Expected[Encoded_Max * 2 + 1];
    size_t Size, i;
    int Loop, Same_Encode = 1, Same_Decode = 1, Same_Modified = 1;
    for (Loop = 0; Loop < 20; Loop++)
        for (Size = 0; Size <= Size_Max; Size++)
        {
            size_t Encoded_Size, Modified_Size = 0;
            for (i = 0; i < Size; i++)
                Raw[i] = (unsigned char)next_random();
            Encoded_Size = reference_encode(Encoded, Raw, Size);
            Same_Encode &= encodes_to(Raw, Size, Encoded, Encoded_Size);
            Same_Decode &= decodes_to(Encoded, Encoded_Size, Raw, Size);

            for (i = 0; i < Encoded_Size; i++)
            {
                Modified[Modified_Size++] = Encoded[i];
                if (!(next_random() % (unsigned int)(Loop + 1)))
                    Modified[Modified_Size++] = " \t\r\n"[next_random() % 4];
            }
            Same_Modified &= decodes_to(Modified, Modified_Size, Raw, Size);
            if (Modified_Size)
            {
                Modified[next_random() % Modified_Size] = (char)next_random();
                Modified_Size = next_random() % (Modified_Size + 1);
            }
            Same_Modified &= decodes_to(Modified, Modified_Size, Expected, reference_decode(Expected, Modified, Modified_Size));
        }
    check(Same_Encode, "compare with reference", "random, encode");
    check(Same_Decode, "compare with reference", "random, decode");
    check(Same_Modified, "compare with reference", "random, decode modified");
}

int main(void)
{
    test_vectors();
    test_decode_lenient();
    test_all_characters();
    test_random();
    printf("C interface: %d checks, %d failed\n", Count, Failed);
    return Failed ? 1 : 0;
}
