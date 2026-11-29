#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
cc -std=gnu89 -DXK_LOG_NATIVE -DXK_OS2PPC -DXK_HOST_64 -I SRC -I INC -I .hostinc -x c TESTS/XKHMOC.C SRC/XKLOG.C SRC/XKNETTH.C SRC/XKCONFIG.C SRC/XKLAN.C SRC/XKLANMO.C SRC/XKHOST.C SRC/XKSYNC.C SRC/XKMSG.C SRC/XKUPI.C SRC/XKUPDEF.C SRC/XKIDMAP.C SRC/XKPART.C SRC/XKETH.C SRC/XKROM.C SRC/XKROMDAT.C -o build/XKNATIVE
build/XKNATIVE --start --test --?
if build/XKNATIVE --lanio et0 info; then echo 'ERROR: mock LAN access unexpectedly succeeded'; exit 1; fi
echo 'PASS hardware switch is opt-in and correctly fails on host without device'
