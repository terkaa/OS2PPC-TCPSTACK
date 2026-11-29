#!/bin/sh
# Host regression for actual SRC/XKLANRX.C, using mock OS/2 mutex/event APIs.
set -eu
cd "$(dirname "$0")"
mkdir -p build/rxinc
cp TESTS/RXOS2.H build/rxinc/os2.h
gcc -w -std=gnu89 -ffunction-sections -fdata-sections -DXK_OS2PPC -DXK_HOST_64 \
  -Ibuild/rxinc -IINC -ISRC -IARP -IVNET -IIP -IICMP -IUDP -ITCP \
  -x c TESTS/RXUNIT.C -Wl,--gc-sections -o build/RXUNIT
./build/RXUNIT
