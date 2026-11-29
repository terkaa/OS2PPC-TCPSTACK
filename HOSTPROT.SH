#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p .hostinc .hostobj
for f in SRC/*.H; do n=$(basename "$f" | tr 'A-Z' 'a-z'); cp "$f" ".hostinc/$n"; done
# Linux's case-sensitive filesystem needs lower-case include aliases for the original C sources.
for d in INC ARP VNET IP ICMP UDP TCP; do
  for f in "$d"/*.H "$d"/*.C; do
    [ -f "$f" ] || continue
    n=$(basename "$f" | tr 'A-Z' 'a-z')
    ln -sf "$(pwd)/$f" ".hostinc/$n" 2>/dev/null || true
  done
done
ok=0
for d in ARP VNET IP ICMP UDP TCP; do
  for f in "$d"/*.C; do
    [ -f "$f" ] || continue
    base=$(basename "$f" .C)
    gcc -x c -std=gnu89 -w -DXK_OS2PPC -DXK_HOST_64 -I.hostinc -ISRC -IINC -IARP -IVNET -IIP -IICMP -IUDP -ITCP -c "$f" -o ".hostobj/${d}_${base}.o"
    ok=$((ok+1))
  done
done
echo "PASS $ok original Arizona protocol source files compiled"
sh HOSTTEST.SH
