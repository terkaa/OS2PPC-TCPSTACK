#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build .siginc
cp TESTS/SIGOS2.H .siginc/os2.h
cc -x c -std=c89 -Wall -Wextra -Werror -I.siginc -ISRC \
 SRC/XKSTOP.C TESTS/SIGMOCK.C TESTS/STOPUT.C -o build/STOPUT
build/STOPUT
