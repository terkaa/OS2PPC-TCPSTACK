#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
cc -x c -std=c89 -Wall -Wextra -DXKS_DNS_UNIT SRC/XKDNS.C TESTS/DNSUT.C -o build/DNSUT
./build/DNSUT
