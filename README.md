# Yet another Base64 encoder/decoder

There are already hundreds of them. This one is:

- a single header, [base64.h](base64.h), to copy in your project, without any dependency
- usable from C (C99 or newer) and C++ (C++11 or newer)
- under the [0BSD license](LICENSE): do what you want, attribution is not required
- small (1.2 KB for encoding and decoding) and reasonably fast, with portable code only: no SIMD, nothing to configure
- tolerant when decoding: line breaks, spaces and missing padding are accepted, and it never throws because of the content

It implements the standard alphabet of [RFC 4648 section 4](https://www.rfc-editor.org/rfc/rfc4648#section-4).
There is no URL alphabet, no line breaks when encoding and no streaming.

If you need the highest speed, use [aklomp/base64](https://github.com/aklomp/base64) instead, see the [comparison](#comparison-with-other-libraries).

## C++

```cpp
#include "base64.h"

std::string Encoded = Base64::encode("foobar");   // "Zm9vYmFy"
std::string Decoded = Base64::decode("Zm9vYmFy"); // "foobar"
```

## C

The caller provides the output buffer, there is no allocation.

```c
#include "base64.h"

// The encoded size is known in advance. The output is not null-terminated
char* Encoded = malloc(BASE64_ENCODED_SIZE(Raw_Size));
size_t Encoded_Size = Base64_encode(Encoded, Raw, Raw_Size);

// The decoded size depends on the content (padding, spaces...): reserve the maximum,
// then use the returned value
unsigned char* Decoded = malloc(BASE64_DECODED_SIZE_MAX(Encoded_Size));
size_t Decoded_Size = Base64_decode(Decoded, Encoded, Encoded_Size);
```

## Decoding of unusual content

| Content | Result |
|---|---|
| Space, tab, CR, LF | Ignored |
| Missing padding | Accepted |
| Padding (`=`) | End of the data, anything after it is ignored |
| Invalid character | End of the data, what is before it is kept |
| Lone last character (6 bits, not enough for a byte) | Ignored |

Errors are not reported. If you need to reject invalid content, this library is not for you.

## Tests

```sh
make test           # C99, C++11 and C++17
make test-sanitize  # with AddressSanitizer and UndefinedBehaviorSanitizer
```

The tests use the RFC 4648 vectors, each byte value at each position of a group, and random content (valid, with spaces, corrupted, truncated) compared to a slow and simple implementation.

## Benchmark

```sh
make bench                              # this library only, up to 100 MB
make bench-others BENCH_MAX=1000000000  # download, build and compare other libraries, up to 1 GB
```

Speed in GB/s of raw (not encoded) data, higher is better. Random data without line breaks, one thread, best of several runs.
Intel Core i7-7800X, Ubuntu 26.04 in WSL 2, GCC 15.2 with `-O2`.

Extra size: code and data (tables included) added to a program by this function alone, compared to the same program with a function returning an empty result.

### Encoding

| Bytes | 100 | 1k | 10k | 100k | 1M | 10M | 100M | 1G | Extra size |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **This library, C** | 1.5 | 1.6 | 1.6 | 1.6 | 1.6 | 1.5 | 1.5 | 1.5 | 0.5 KB |
| **This library, C++** | 1.3 | 1.5 | 1.6 | 1.6 | 1.6 | 1.4 | 0.8 | 0.8 | 1.1 KB |
| cpp-base64 | 0.4 | 0.5 | 0.5 | 0.5 | 0.5 | 0.5 | 0.3 | 0.3 | 3.3 KB |
| tobiaslocker/base64 | 1.2 | 1.4 | 1.4 | 1.4 | 1.4 | 1.3 | 0.7 | 0.6 | 1.6 KB |
| modp_b64 | 1.6 | 1.7 | 1.7 | 1.7 | 1.7 | 1.6 | 1.6 | 1.6 | 1.4 KB |
| OpenSSL | 1.6 | 1.6 | 1.7 | 1.7 | 1.7 | 1.6 | 1.6 | 1.5 | 5469.4 KB |
| aklomp/base64, plain C | 2.7 | 4.2 | 4.4 | 4.4 | 4.5 | 3.9 | 3.8 | 3.8 | 81.9 KB |
| aklomp/base64, AVX2 | 4.7 | 16.0 | 21.8 | 19.9 | 14.1 | 6.2 | 5.4 | 5.4 | 81.9 KB |

### Decoding

| Bytes | 100 | 1k | 10k | 100k | 1M | 10M | 100M | 1G | Extra size |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **This library, C** | 1.1 | 1.2 | 1.2 | 1.2 | 1.2 | 1.2 | 1.2 | 1.1 | 0.7 KB |
| **This library, C++** | 1.3 | 1.6 | 1.7 | 1.7 | 1.6 | 1.5 | 0.9 | 0.9 | 1.4 KB |
| cpp-base64 | 0.3 | 0.1 | 0.1 | 0.1 | 0.1 | 0.1 | 0.1 | 0.1 | 4.9 KB |
| tobiaslocker/base64 | 1.4 | 1.9 | 2.0 | 1.9 | 1.9 | 1.8 | 1.0 | 0.9 | 6.8 KB |
| modp_b64 | 2.6 | 2.9 | 2.9 | 3.0 | 3.0 | 2.7 | 2.7 | 2.6 | 5.1 KB |
| OpenSSL | 0.9 | 1.0 | 1.0 | 1.0 | 1.0 | 1.0 | 1.0 | 1.0 | 5469.4 KB |
| aklomp/base64, plain C | 2.1 | 2.9 | 2.8 | 2.7 | 2.7 | 2.5 | 2.5 | 2.4 | 81.9 KB |
| aklomp/base64, AVX2 | 3.0 | 12.4 | 14.2 | 13.8 | 13.1 | 6.1 | 5.7 | 5.6 | 81.9 KB |

- The functions returning a string (this library in C++, cpp-base64, tobiaslocker/base64) include the allocation of the result, the others write in a buffer which is already allocated. This is most visible with big sizes.
- The size of OpenSSL is the one of its static library, nearly complete because its parts depend on each other. It is usually a shared library, already on the system.
- aklomp/base64 always includes encoding, decoding and all the SIMD versions for the platform, the best one is chosen at runtime.
- aklomp/base64 is built with its own makefile (`-O3`), OpenSSL 3.5.5 is the package of the distribution.
- For this library, the difference between C and C++ when decoding small sizes comes from the code generated by the compiler, the algorithm is the same.
- The other libraries do not handle unusual content in the same way, only valid content is compared here.

## Comparison with other libraries

Speeds are without SIMD unless specified, from 1 kB to 1 MB, from the benchmark above. Extra size is for encoding and decoding together.

| Library | Pros | Cons |
|---|---|---|
| **This library** | Single header, C and C++<br>Accepts spaces, line breaks and missing padding<br>Keeps the data before an error<br>Smallest (1.2 KB)<br>No attribution required | Average speed (1.5 to 1.6 GB/s for encoding, 1.2 to 1.7 GB/s for decoding)<br>Errors are not reported<br>No SIMD, no URL alphabet |
| [modp_b64](https://github.com/client9/stringencoders) | Fastest decoding without SIMD (2.9 to 3.0 GB/s)<br>Small (6.5 KB)<br>Errors are reported | Rejects spaces, line breaks and missing padding<br>Average encoding speed (1.7 GB/s)<br>Tables generated by a separate program, big-endian to be configured<br>No commit since 2018 |
| [aklomp/base64](https://github.com/aklomp/base64) | By far the fastest with SIMD (12 to 22 GB/s with AVX2)<br>Fastest encoding without SIMD (4.2 to 4.5 GB/s)<br>Errors are reported<br>Streaming | Rejects spaces and line breaks<br>Several files to build, with specific compiler options for SIMD<br>82 KB with all the x86 SIMD versions |
| [cpp-base64](https://github.com/ReneNyffenegger/cpp-base64) | Simple interface<br>URL alphabet, line breaks when encoding (PEM, MIME)<br>Accepts missing padding | Slowest (0.5 GB/s for encoding, 0.1 GB/s for decoding)<br>Throws an exception if the content is invalid<br>Accepts LF only with an option, rejects CR and spaces |
| [tobiaslocker/base64](https://github.com/tobiaslocker/base64) | Single header<br>Good decoding speed (1.9 to 2.0 GB/s), average encoding speed (1.4 GB/s) | C++17 only, no C interface<br>Throws an exception if the content is invalid, including spaces, line breaks and missing padding |
| [OpenSSL](https://github.com/openssl/openssl) (`EVP_EncodeBlock`, `EVP_DecodeBlock`) | Often already installed<br>Widely used | Slower decoding (1.0 GB/s)<br>Rejects spaces and line breaks inside the content, and missing padding<br>Padding is counted in the decoded size<br>Very big if used only for that (5.5 MB as a static library) |

Handling of unusual content, tested with the simple decoding function of each library:

| Library | Line break | Space | Missing padding | Invalid character |
|---|---|---|---|---|
| **This library** | Ignored | Ignored | Accepted | Stops, previous data is kept |
| modp_b64 | Error | Error | Error | Error |
| aklomp/base64 | Error | Error | Error, but the data is complete | Error, previous data is provided |
| cpp-base64 | Exception, LF ignored with an option | Exception | Accepted | Exception |
| tobiaslocker/base64 | Exception | Exception | Exception | Exception |
| OpenSSL | Error | Error | Error | Error |

| Library | License | Version tested |
|---|---|---|
| **This library** | 0BSD | |
| modp_b64 | MIT | e1448a9 |
| aklomp/base64 | BSD-2-Clause | 096abd8 |
| cpp-base64 | zlib | 951de60 |
| tobiaslocker/base64 | MIT | 8d96a2a |
| OpenSSL | Apache-2.0 | 3.5.5 |
