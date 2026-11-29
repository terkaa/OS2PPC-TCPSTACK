#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build .siginc
cp TESTS/SIGOS2.H .siginc/os2.h
${CC:-cc} -x c -std=c89 -Wall -Wextra -Werror -I.siginc -ISRC \
 SRC/NSQUERY.C SRC/XKSTOP.C TESTS/SIGMOCK.C TESTS/NSQSTUB.C -o build/NSQUERY
build/NSQUERY example.com > build/NSQPASS.TXT
grep -q 'NSQUERY OK records=2' build/NSQPASS.TXT
if build/NSQUERY fail.invalid > build/NSQFAIL.TXT; then
 echo 'Expected nonzero error for failed resolution'; exit 1
fi
grep -q 'NSQUERY FAIL' build/NSQFAIL.TXT
if TEST_INT=1 build/NSQUERY example.com > build/NINT.OUT; then exit 1; else test "$?" -eq 130; fi
grep -q "NSQUERY interrupted" build/NINT.OUT
echo 'HOSTNSQ PASS (format/error tests with mock resolver)'
