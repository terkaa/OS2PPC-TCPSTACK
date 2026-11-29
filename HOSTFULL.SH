#!/bin/sh
set -eu
cd "$(dirname "$0")"
sh HOSTPROT.SH >/dev/null
CFLAGS="-w -std=gnu89 -DXK_LOG_NATIVE -DXK_OS2PPC -DXK_HOST_64 -DXK_FULL_PROTOCOL -I.hostinc -IINC -ISRC -IARP -IVNET -IIP -IICMP -IUDP -ITCP"
for name in XKNETMAP XKHSTREG XKSESSGC XKOCSUM XKUDPHDR XKROM XKROMDAT XKSEM; do
    gcc $CFLAGS -c -x c "SRC/$name.C" -o "build/$name.o"
done
gcc $CFLAGS -c -x c SRC/XKLOG.C -o build/XKLOG.o
gcc $CFLAGS -c -x c SRC/XKHOST.C -o build/XKHOST.o
for name in XKCONFIG XKGRAPH XKPEER XKPEERX XKNETTH XKLAN XKLANMO XKSYNC XKMSG XKUPI XKUPDEF XKIDMAP XKPART XKETH; do
    gcc $CFLAGS -c -x c "SRC/$name.C" -o "build/$name.o"
done
gcc $CFLAGS -c -x c TESTS/XKHMOC.C -o build/XKHMOC.o
gcc .hostobj/*.o build/XKLOG.o build/XKHMOC.o build/XKNETMAP.o build/XKHSTREG.o build/XKSESSGC.o build/XKOCSUM.o \
    build/XKUDPHDR.o build/XKROM.o build/XKROMDAT.o build/XKSEM.o \
    build/XKCONFIG.o build/XKGRAPH.o build/XKPEER.o build/XKPEERX.o build/XKNETTH.o build/XKLAN.o build/XKLANMO.o build/XKHOST.o build/XKSYNC.o \
    build/XKMSG.o build/XKUPI.o build/XKUPDEF.o build/XKIDMAP.o build/XKPART.o build/XKETH.o \
    -o build/XKFULLHOST
./build/XKFULLHOST --start --test --?
./build/XKFULLHOST --graph
./build/XKFULLHOST --peer-unit
echo 'PASS: full protocol object link and existing native runtime regression tests'
