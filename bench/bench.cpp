// SPDX-License-Identifier: 0BSD
// Speed of encoding and decoding, optionally compared to other libraries (BENCH_OTHERS)
// Usage: bench [maximum size in bytes, default 100000000] [file with the sizes of the functions, from size.sh]
#include "../base64.h"
#ifdef BENCH_OTHERS
    #include "cpp-base64/base64.h"
    #include "tobiaslocker/include/base64.hpp"
    #include "stringencoders/src/modp_b64.h"
    #include "aklomp/include/libbase64.h"
    #include <openssl/evp.h>
    // The codec must be forced: with no flag, the library keeps the last forced one
    #if defined(__x86_64__)
        #define AKLOMP_SIMD_NAME "AVX2"
        #define AKLOMP_SIMD_FLAG BASE64_FORCE_AVX2
    #elif defined(__aarch64__)
        #define AKLOMP_SIMD_NAME "NEON"
        #define AKLOMP_SIMD_FLAG BASE64_FORCE_NEON64
    #endif
#endif
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using std::string;

// Input and output of a test. The functions with a buffer provided by the caller use Out,
// the ones returning a string include the allocation, as in real usage
struct data
{
    string Raw;
    string Encoded;
    std::vector<char> Out;
};

// Return the size of the output, and compare it to the expected content if requested
typedef size_t (*function)(data& Data, bool Check);

static size_t result(const char* Out, size_t Size, const string& Expected, bool Check)
{
    if (Check && (Size != Expected.size() || memcmp(Out, Expected.data(), Size)))
        return (size_t)-1;
    return Size;
}
static size_t result(const string& Out, const string& Expected, bool Check)
{
    return result(Out.data(), Out.size(), Expected, Check);
}

struct codec
{
    const char* Name;
    function Encode;
    function Decode;
};
static const codec Codecs[] =
{
    { "**This library, C**",
        [](data& D, bool Check) { return result(D.Out.data(), Base64_encode(D.Out.data(), D.Raw.data(), D.Raw.size()), D.Encoded, Check); },
        [](data& D, bool Check) { return result(D.Out.data(), Base64_decode(D.Out.data(), D.Encoded.data(), D.Encoded.size()), D.Raw, Check); } },
    { "**This library, C++**",
        [](data& D, bool Check) { return result(Base64::encode(D.Raw), D.Encoded, Check); },
        [](data& D, bool Check) { return result(Base64::decode(D.Encoded), D.Raw, Check); } },
#ifdef BENCH_OTHERS
    { "cpp-base64",
        [](data& D, bool Check) { return result(base64_encode(D.Raw), D.Encoded, Check); },
        [](data& D, bool Check) { return result(base64_decode(D.Encoded), D.Raw, Check); } },
    { "tobiaslocker/base64",
        [](data& D, bool Check) { return result(base64::to_base64(D.Raw), D.Encoded, Check); },
        [](data& D, bool Check) { return result(base64::from_base64(D.Encoded), D.Raw, Check); } },
    { "modp_b64",
        [](data& D, bool Check) { return result(D.Out.data(), modp_b64_encode(D.Out.data(), D.Raw.data(), D.Raw.size()), D.Encoded, Check); },
        [](data& D, bool Check) { return result(D.Out.data(), modp_b64_decode(D.Out.data(), D.Encoded.data(), D.Encoded.size()), D.Raw, Check); } },
    { "OpenSSL",
        [](data& D, bool Check) { return result(D.Out.data(), (size_t)EVP_EncodeBlock((unsigned char*)D.Out.data(), (const unsigned char*)D.Raw.data(), (int)D.Raw.size()), D.Encoded, Check); },
        [](data& D, bool Check) {
            // The padding is counted in the returned size
            const int Size = EVP_DecodeBlock((unsigned char*)D.Out.data(), (const unsigned char*)D.Encoded.data(), (int)D.Encoded.size());
            return result(D.Out.data(), Size < 0 ? 0 : (size_t)Size - (D.Encoded.size() / 4 * 3 - D.Raw.size()), D.Raw, Check); } },
    { "aklomp/base64, plain C",
        [](data& D, bool Check) { size_t Size = 0; base64_encode(D.Raw.data(), D.Raw.size(), D.Out.data(), &Size, BASE64_FORCE_PLAIN); return result(D.Out.data(), Size, D.Encoded, Check); },
        [](data& D, bool Check) { size_t Size = 0; base64_decode(D.Encoded.data(), D.Encoded.size(), D.Out.data(), &Size, BASE64_FORCE_PLAIN); return result(D.Out.data(), Size, D.Raw, Check); } },
#ifdef AKLOMP_SIMD_FLAG
    { "aklomp/base64, " AKLOMP_SIMD_NAME,
        [](data& D, bool Check) { size_t Size = 0; base64_encode(D.Raw.data(), D.Raw.size(), D.Out.data(), &Size, AKLOMP_SIMD_FLAG); return result(D.Out.data(), Size, D.Encoded, Check); },
        [](data& D, bool Check) { size_t Size = 0; base64_decode(D.Encoded.data(), D.Encoded.size(), D.Out.data(), &Size, AKLOMP_SIMD_FLAG); return result(D.Out.data(), Size, D.Raw, Check); } },
#endif
#endif
};
static const size_t Codecs_Count = sizeof(Codecs) / sizeof(*Codecs);

// GB of raw data per second, best of several runs
static double speed(function Function, data& Data, const char* Name)
{
    typedef std::chrono::steady_clock clock;
    if (Function(Data, true) == (size_t)-1)
    {
        fprintf(stderr, "Wrong result: %s, %zu bytes\n", Name, Data.Raw.size());
        exit(1);
    }

    static volatile size_t Sink;
    const size_t Loops = std::max((size_t)1, (size_t)1000000 / Data.Raw.size());
    double Best = 0, Total = 0;
    for (int Run = 0; Run < 1 || Total < 0.1; Run++)
    {
        const auto Begin = clock::now();
        for (size_t i = 0; i < Loops; i++)
            Sink = Function(Data, false);
        const double Time = std::chrono::duration<double>(clock::now() - Begin).count();
        Total += Time;
        Best = std::max(Best, (double)Loops * (double)Data.Raw.size() / 1e9 / Time);
    }
    (void)Sink;
    return Best;
}

static string size_name(size_t Size)
{
    const char* const Units[] = { "", "k", "M", "G" };
    size_t Unit = 0;
    for (; Unit < 3 && Size % 1000 == 0; Unit++)
        Size /= 1000;
    return std::to_string(Size) + Units[Unit];
}

int main(int argc, char* argv[])
{
    const size_t Size_Max = argc > 1 ? (size_t)strtoull(argv[1], NULL, 10) : 100000000;
    std::vector<size_t> Sizes;
    for (size_t Size = 100; Size <= Size_Max; Size *= 10)
        Sizes.push_back(Size);

    // Size added by each function
    std::vector<unsigned long> Extra[2];
    if (argc > 2)
    {
        FILE* File = fopen(argv[2], "r");
        unsigned long Encode, Decode;
        while (File && fscanf(File, "%lu %lu", &Encode, &Decode) == 2)
        {
            Extra[0].push_back(Encode);
            Extra[1].push_back(Decode);
        }
        if (File)
            fclose(File);
        if (Extra[0].size() != Codecs_Count)
        {
            fprintf(stderr, "Wrong file: %s\n", argv[2]);
            return 1;
        }
    }

    std::vector<double> Speeds[2][Codecs_Count];
    for (size_t Size : Sizes)
    {
        fprintf(stderr, "%zu bytes\n", Size);
        data Data;
        Data.Raw.resize(Size);
        unsigned long long Random = 88172645463325252ULL; // xorshift64
        for (size_t i = 0; i < Size; i++)
        {
            if (!(i % 8))
            {
                Random ^= Random << 13;
                Random ^= Random >> 7;
                Random ^= Random << 17;
            }
            Data.Raw[i] = (char)(unsigned char)(Random >> (i % 8 * 8));
        }
        Data.Encoded = Base64::encode(Data.Raw);
        Data.Out.resize(Data.Encoded.size() + 16);
        for (size_t i = 0; i < Codecs_Count; i++)
        {
            Speeds[0][i].push_back(0);
            Speeds[1][i].push_back(0);
        }

        // Several rounds, so a temporary load of the machine does not penalize a library
        for (int Round = 0; Round < 3; Round++)
            for (size_t i = 0; i < Codecs_Count; i++)
            {
                Speeds[0][i].back() = std::max(Speeds[0][i].back(), speed(Codecs[i].Encode, Data, Codecs[i].Name));
                Speeds[1][i].back() = std::max(Speeds[1][i].back(), speed(Codecs[i].Decode, Data, Codecs[i].Name));
            }
    }

    for (int Decode = 0; Decode < 2; Decode++)
    {
        printf("%s, GB/s:\n\n| Bytes |", Decode ? "\nDecoding" : "Encoding");
        for (size_t Size : Sizes)
            printf(" %s |", size_name(Size).c_str());
        if (argc > 2)
            printf(" Extra size |");
        printf("\n|---|");
        for (size_t i = 0; i < Sizes.size(); i++)
            printf("---:|");
        if (argc > 2)
            printf("---:|");
        printf("\n");
        for (size_t i = 0; i < Codecs_Count; i++)
        {
            printf("| %s |", Codecs[i].Name);
            for (double Speed : Speeds[Decode][i])
                printf(" %.1f |", Speed);
            if (argc > 2)
                printf(" %.1f KB |", (double)Extra[Decode][i] / 1000);
            printf("\n");
        }
    }
}
