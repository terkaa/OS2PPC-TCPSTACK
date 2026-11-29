#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
cc -std=c89 -Wall -Wextra -pedantic -DXK_LOG_CLIENT -ISRC SRC/FTPCLI.C SRC/XKLOG.C TESTS/FTPMOCK.C -o build/FTPTEST
printf 'user\npass\nls\ndir\nquit\n' | build/FTPTEST 127.0.0.1 > build/NORM.OUT 2>&1
grep -q 'ABC.TXT' build/NORM.OUT
! grep -Eq 'FDBG|SDIAG|Passive data connection|227 Entering|200 Type set|Commands:' build/NORM.OUT
printf 'user\npass\nls\ndir\nquit\n' | build/FTPTEST 127.0.0.1 --verbose --debug build/FTP05.LOG > build/VERB.OUT 2>&1
grep -q 'FDBG T01 begin NLST' build/VERB.OUT
grep -q 'FDBG T01 begin LIST' build/VERB.OUT
grep -q 'FDBG T01 begin NLST' build/FTP05.LOG
printf 'user\npass\nls\ndir\nquit\n' | build/FTPTEST 127.0.0.1 --debug build/FTP05.LOG > build/DBG.OUT 2>&1
! grep -q 'FDBG' build/DBG.OUT
grep -q 'FDBG T01 begin LIST' build/FTP05.LOG
printf 'PASS: NLST, LIST, quiet console, verbose, persistent --debug\n'
