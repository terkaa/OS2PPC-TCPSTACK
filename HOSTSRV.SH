#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p .srvinc build
cp TESTS/OS2EXT.H .srvinc/os2.h
# Scripts HOSTFULL/HOSTLIVE already create lowercase include aliases.
# For standalone execution, add missing header aliases to the host include dir.
for d in SRC INC ARP VNET IP ICMP UDP TCP; do
 for f in "$d"/*.H; do
  [ -f "$f" ] || continue
  l=$(printf '%s' "${f##*/}" | tr '[:upper:]' '[:lower:]')
  [ -e ".srvinc/$l" ] || ln -s "../$f" ".srvinc/$l"
 done
done
cc -x c -std=gnu89 -DXK_OS2_NATIVE_THREADS -DXK_FULL_PROTOCOL -DXK_OS2PPC \
 -I.srvinc -ISRC -IINC -IARP -IVNET -IIP -IICMP -IUDP -ITCP \
 TESTS/SRVUT.C SRC/XKLOOP.C -o build/SRVUT
./build/SRVUT
