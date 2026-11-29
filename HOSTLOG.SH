#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
rm -f build/LOGUT.LOG
gcc -std=c89 -Wall -Wextra -DXK_LOG_CLIENT -ISRC -x c SRC/XKLOG.C TESTS/LOGUT.C -o build/LOGUT
./build/LOGUT
# Compile the real socket client with logger instrumentation enabled.
cp TESTS/OS2MIN.H .hostinc/os2.h
gcc -std=gnu89 -w -DXK_LOG_CLIENT -I.hostinc -ISRC -ITESTS -x c SRC/XKLOG.C SRC/XKSOCK.C TESTS/SOCKUT.C -o build/SOCKLOG
./build/SOCKLOG >/dev/null
printf 'PASS XKSOCK with logging compiled and unit tests passed\n'
