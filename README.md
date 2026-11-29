# x-kernel 3.2 OS/2 PowerPC — Stage 11 (static full graph bootstrap)

This increment starts from Stage 10 and retains the original Arizona ARP, vnet, IPv4, ICMP, UDP and TCP objects, the native UPI/Msg/runtime and the LANIO adapter. It **does not implement a synthetic TCP handshake**. The platform semaphore is still deliberately nonblocking/test-only, the event clock is virtual, and Ethernet hardware is not tested.

## MetaWare build

At the extracted package root:

    NMAKE -f FULL.MAK

Run (without Ethernet hardware):

    XKNATIVE --start --test --proto --graph --?

Or simply `XKNATIVE` to run these checks together. `--graph` is new: it creates and initializes the original protocol graph with an in-memory Ethernet mock and a static ARP ROM binding of IP `10.0.0.2` to MAC `00:11:22:33:44:55`. It verifies ARP_GETMYBINDING and VNET_GETNUMINTERFACES (one interface). It then initializes original IP, ICMP, UDP and TCP. The generated graph test does not create any TCP sessions or exchange synthetic SYN packets.

`--lanio [et0 [info|rx [mac]]]` retains the optional Stage 8 hardware path. This remains separate from `--graph` and has not been tested on physical Ethernet hardware.

`NMAKE -f SRC\XKNATIVE.MAK` continues to build the smaller Stage 8 target if needed (without `--proto`/`--graph`).

## Fixes incorporated from the MetaWare compilation session

- `SRC/PLATFORM.H`: declarations for `semInit`, `semWait`, `semSignal` (implementations remain in `SRC/XKSEM.C`).
- `SRC/XTYPE.H`: BSD `caddr_t` typedef for the MetaWare TCP headers.
- `SRC/XKHOST.C`: real `htonl` and `ntohl` linker symbols, implemented by a 32-bit byte-swap routine. No multiline macro required. Also extends prototype number lookup for ARP/RARP, IP, ICMP, UDP and TCP.
- `SRC/XKIDMAP.C`: rewrite the intentional cache assignment as a separate statement to avoid MetaWare assignment-in-condition warning.
- `SRC/XKOCSUM.C`: the `long`-to-`int` argument cast remains in place.
- `.DEF`: retains quoted `.so` imports; no unsupported `EXEFORMAT`/`EXETYPE` directives.

## Host verification

`sh HOSTFULL.SH` builds the original 29 protocol objects, UPI, message and mapping runtime, Ethernet, utilities, and `SRC/XKGRAPH.C`. The resulting host executable passes its existing Ethernet/runtime tests plus protocol-object initialization and original ARP/vnet/IP/ICMP/UDP/TCP graph initialization.

The Stage 11 graph only verifies static setup. A true TCP SYN/SYN-ACK/ACK test requires asynchronous packet dispatch and functional blocking semaphores; do not interpret startup or link success as TCP correctness. The runtime still needs wall-clock timer integration, driver receive concurrency and full TCP session tests before use on live Ethernet.

## File layout

- `SRC/XKGRAPH.C`: Stage 11 real protocol graph initialization and checks, using a mock lower Ethernet driver
- `SRC/XKNETTH.C`: CLI and existing regressions (`--graph` added)
- `FULL.MAK`: MetaWare full-program target
- `HOSTFULL.SH`: host build/verification
- `ARP/`, `VNET/`, `IP/`, `ICMP/`, `UDP/`, `TCP/`: original protocol sources retained

All paths are checked for case-insensitive filename collisions. Builds have **not** been verified on MetaWare after these changes; C89 host compilation is not a substitute for PowerPC execution.
