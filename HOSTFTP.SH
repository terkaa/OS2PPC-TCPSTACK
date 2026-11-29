#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build .siginc
cp TESTS/SIGOS2.H .siginc/os2.h
cc -x c -std=c89 -Wall -Wextra -Werror -DXK_LOG_CLIENT -I.siginc -ISRC \
 SRC/FTPCLI.C SRC/XKSTOP.C SRC/XKLOG.C TESTS/SIGMOCK.C TESTS/FTPSTUB.C -o build/FTPTEST
rm -f build/QDBG.LOG build/BDBG.LOG
./build/FTPTEST 192.168.0.12 > build/QUIET.OUT 2>&1 || test "$?" -eq 3
! grep -E 'FDBG |SDIAG ' build/QUIET.OUT
./build/FTPTEST 192.168.0.12 --debug build/QDBG.LOG > build/DEBUG.OUT 2>&1 || test "$?" -eq 3
! grep -E 'FDBG |SDIAG ' build/DEBUG.OUT
grep -q 'FDBG C01' build/QDBG.LOG
grep -q 'SDIAG STUB' build/QDBG.LOG
./build/FTPTEST --verbose 192.168.0.12 > build/VERB.OUT 2>&1 || test "$?" -eq 3
grep -q 'FDBG C01' build/VERB.OUT
grep -q 'SDIAG STUB' build/VERB.OUT
./build/FTPTEST --debug build/BDBG.LOG --verbose 192.168.0.12 > build/BOTH.OUT 2>&1 || test "$?" -eq 3
grep -q 'FDBG C01' build/BOTH.OUT
grep -q 'FDBG C01' build/BDBG.LOG
grep -q 'SDIAG STUB' build/BDBG.LOG
./build/FTPTEST 192.168.0.12 --debug > build/BAD.OUT 2>&1 && exit 1 || test "$?" -eq 2
grep -q 'requires filename' build/BAD.OUT
if TEST_INT=1 build/FTPTEST 192.168.0.12 > build/FINT.OUT; then exit 1; else test "$?" -eq 130; fi
grep -q "FTP interrupted by Ctrl+C" build/FINT.OUT
printf 'PASS: FTP CLI options, diagnostics and signal init/cleanup (mock backend)\n'
