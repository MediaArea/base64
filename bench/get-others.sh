#!/bin/sh
# SPDX-License-Identifier: 0BSD
# Download and build the other libraries used by the comparison, each at a fixed commit
# Usage: get-others.sh <directory>
set -e

# Unused functions can be removed by the linker, for the measure of the size
SECTIONS="-ffunction-sections -fdata-sections"

mkdir -p "$1"
cd "$1"

get() { # directory, repository, commit
    [ -d "$1/.git" ] || git init -q "$1"
    git -C "$1" fetch -q --depth 1 "https://github.com/$2.git" "$3"
    git -C "$1" -c advice.detachedHead=false checkout -q FETCH_HEAD
}
get cpp-base64     ReneNyffenegger/cpp-base64 951de609dbe27ce8864dfe47323c4ade96bee86e
get aklomp         aklomp/base64              096abd8427f802643a700abd0c578b682d8c64b2
get tobiaslocker   tobiaslocker/base64        8d96a2a737ac1396304b1de289beb3a5ea0cb752
get stringencoders client9/stringencoders     e1448a9415f4ebf6f559c86718193ba067cbb99d

# cpp-base64
$CXX -std=c++17 $CXXFLAGS $SECTIONS -c cpp-base64/base64.cpp -o cpp-base64.o

# modp_b64, with its generated tables and without its configure script
(
    cd stringencoders/src
    : > config.h
    $CC $CFLAGS -I. modp_b64_gen.c arraytoc.c -o modp_b64_gen
    ./modp_b64_gen > modp_b64_data.h
    $CC $CFLAGS $SECTIONS -I. -c modp_b64.c -o ../../modp_b64.o
)

# aklomp/base64, with its own makefile and options
(
    unset CXXFLAGS MAKEFLAGS MFLAGS
    export CFLAGS="$SECTIONS" # Added to the ones of the makefile
    rm -f lib/libbase64.o
    case "$(uname -m)" in
        x86_64)
            SSSE3_CFLAGS=-mssse3 SSE41_CFLAGS=-msse4.1 SSE42_CFLAGS=-msse4.2 AVX_CFLAGS=-mavx AVX2_CFLAGS=-mavx2 \
                make -s -C aklomp CC="$CC" lib/libbase64.o ;;
        aarch64|arm64)
            NEON64_CFLAGS=" " make -s -C aklomp CC="$CC" lib/libbase64.o ;;
        *)
            make -s -C aklomp CC="$CC" lib/libbase64.o ;;
    esac
)
