#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p .hostinc build
cp TESTS/OS2MIN.H .hostinc/os2.h
gcc -x c -std=gnu89 -Wall -Wextra -I.hostinc -ISRC -ITESTS SRC/XKSOCK.C TESTS/SOCKUT.C -o build/SOCKUT
./build/SOCKUT
