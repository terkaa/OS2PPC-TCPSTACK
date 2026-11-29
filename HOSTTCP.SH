#!/bin/sh
# Full original x-kernel TCP graph + two independent, simulated, inbound TCP peers.
set -eu
cd "$(dirname "$0")"
sh HOSTFULL.SH >/dev/null
CFLAGS='-w -std=gnu89 -DXK_LOG_NATIVE -DXK_OS2PPC -DXK_HOST_64 -DXK_HOST_LIVE_TEST -DXK_FULL_PROTOCOL -I.hostinc -IINC -ISRC -IARP -IVNET -IIP -IICMP -IUDP -ITCP'
gcc $CFLAGS -c -x c SRC/XKNETTH.C -o build/XKNETLIVE_TEST.o
gcc $CFLAGS -c -x c TESTS/TCPLIVE.C -o build/TCPLIVE.o
gcc .hostobj/*.o build/XKLOG.o build/TCPLIVE.o build/XKNETMAP.o build/XKHSTREG.o build/XKSESSGC.o build/XKOCSUM.o build/XKUDPHDR.o build/XKROM.o build/XKROMDAT.o build/XKSEM.o build/XKCONFIG.o build/XKGRAPH.o build/XKPEER.o build/XKPEERX.o build/XKNETLIVE_TEST.o build/XKLAN.o build/XKHOST.o build/XKSYNC.o build/XKMSG.o build/XKUPI.o build/XKUPDEF.o build/XKIDMAP.o build/XKPART.o build/XKETH.o -o build/XK2PEER
./build/XK2PEER --lanio et0 live 001122334455 10.0.0.2 9
