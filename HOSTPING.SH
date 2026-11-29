#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build .pinginc
cp TESTS/SIGOS2.H .pinginc/os2.h
cc -x c -std=c89 -Wall -Wextra -Werror -DXK_LOG_CLIENT \
 -I.pinginc -ISRC SRC/PING.C SRC/XKSTOP.C SRC/XKLOG.C \
 TESTS/SIGMOCK.C TESTS/PINGUT.C -o build/PINGUT
build/PINGUT 192.168.0.12 -n 3 > build/PING.OUT
grep -q 'sent=3 received=3 lost=0' build/PING.OUT
grep -q 'RTT min/avg/max: 100/110/120 ms' build/PING.OUT
build/PINGUT 192.168.0.12 -n 2 --debug build/PING.LOG > /dev/null
test -s build/PING.LOG
if TEST_INT=1 build/PINGUT 192.168.0.12 -t > build/PINT.OUT; then exit 1; else test "$?" -eq 130; fi
grep -q "PING interrupted by Ctrl+C" build/PINT.OUT
printf 'PASS PING option parsing, output and logging (mock backend)\n'
