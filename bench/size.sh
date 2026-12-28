#!/bin/sh
# SPDX-License-Identifier: 0BSD
# Size added to a program by each function (code and data, tables included), in bytes,
# compared to the same program which does nothing. Unused functions are removed by the linker.
# 1 line per library, in the same order as in bench.cpp: size for encoding, size for decoding
# Usage: size.sh <directory of the other libraries>
set -e
O="$1"

get() { # output, options...
    Name="$O/size-$1"; shift
    $CXX -std=c++17 $CXXFLAGS -ffunction-sections -fdata-sections -I"$O" bench/size.cpp "$@" -Wl,--gc-sections -o "$Name"
    size "$Name" | awk 'NR == 2 { print $1 + $2 }'
}
Empty_0=$(get empty-0 -DSTRING=0 -DDECODE=0)
Empty_1=$(get empty-1 -DSTRING=1 -DDECODE=0)

line() { # index, returns a string, objects and libraries...
    Codec=$1; String=$2; shift 2
    [ "$String" = 1 ] && Empty=$Empty_1 || Empty=$Empty_0
    Encode=$(get "$Codec-0" -DCODEC="$Codec" -DSTRING="$String" -DDECODE=0 "$@")
    Decode=$(get "$Codec-1" -DCODEC="$Codec" -DSTRING="$String" -DDECODE=1 "$@")
    echo "$((Encode - Empty)) $((Decode - Empty))"
}
line 0 0
line 1 1
line 2 1 "$O/cpp-base64.o"
line 3 1
line 4 0 "$O/modp_b64.o"
# Static library, without its own dependencies (compression...): the program is not run, only measured
line 5 0 -l:libcrypto.a -Wl,--unresolved-symbols=ignore-all
line 6 0 "$O/aklomp/lib/libbase64.o"
line 7 0 "$O/aklomp/lib/libbase64.o" # The codec is chosen at runtime, all are always included
